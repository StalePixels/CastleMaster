#!/bin/sh
# The tests that run on a computer: the original's own code against the new rules,
# view and sounds. See test/README.md.
#   test/run.sh [seeds]
# With a built NEX, its own compiled rules and view run in the Z80 core too. CM_BUILD
# is release, the default, or debug.
set -e
cd "$(dirname "$0")/.."
: "${Z80_CORE:?the folder of github.com/superzazu/z80, with z80.c and z80.h}"
DISK="original/Castle Master.dsk"
[ -f "$DISK" ] || { echo "$DISK is missing" >&2; exit 1; }
SEEDS=${1:-60}
OUT=build/test
mkdir -p $OUT
RULES="src/rules/room.c src/rules/script.c src/rules/move.c src/rules/act.c src/rules/state.c"
CC="${CC:-cc} -O2 -DHOST -Wall -Wextra -Isrc -Itest/rules -I$Z80_CORE"
${CC%% *} -O2 -w -c "$Z80_CORE/z80.c" -o $OUT/z80.o
$CC test/rules/compare.c test/rules/original.c $RULES $OUT/z80.o -o $OUT/rules &
$CC test/view/compare.c test/rules/original.c $RULES src/view/view.c src/view/order.c src/view/paint.c \
    src/view/colours.c src/view/sine.c $OUT/z80.o -o $OUT/view &
$CC test/sound/compare.c test/rules/original.c $OUT/z80.o -o $OUT/sound &
wait
for job in 0 1 2 3; do
    timeout 55 $OUT/rules "$DISK" "$SEEDS" 60 $((1 + job * SEEDS)) > $OUT/rules.$job 2>&1 &
done
timeout 55 $OUT/view "$DISK" 1 300 > $OUT/view.txt 2>&1 &
$OUT/sound "$DISK" > $OUT/sound.txt 2>&1 || echo "sounds: see $OUT/sound.txt"
wait
for job in 0 1 2 3; do tail -n 1 $OUT/rules.$job; done
tail -n 1 $OUT/view.txt
export CM_NEX=build/${CM_BUILD:-release}/CastleMaster.nex CM_MAP=build/${CM_BUILD:-release}/tmp/CastleMaster.map
if [ -f "$CM_NEX" ]; then
    $CC test/rules/compare.c test/rules/original.c test/rules/next.c $OUT/z80.o -o $OUT/rules_next &
    $CC -DNEXT_VIEW test/view/next.c test/rules/original.c test/rules/next.c $RULES src/view/view.c src/view/order.c \
        src/view/paint.c src/view/colours.c src/view/sine.c $OUT/z80.o -o $OUT/view_next &
    wait
    for job in 0 1 2; do
        timeout 55 $OUT/rules_next "$DISK" 15 60 $((1 + job * 15)) > $OUT/rules_next.$job 2>&1 &
    done
    timeout 55 $OUT/view_next "$DISK" 60 1 > $OUT/view_next.txt 2>&1 || true
    wait
    echo "$CM_NEX:"
    for job in 0 1 2; do tail -n 1 $OUT/rules_next.$job; done
    tail -n 1 $OUT/view_next.txt
fi
grep -c DIFFERENT $OUT/sound.txt | sed 's/$/ sounds are different/'
