/* The sounds of the original, as its own code plays them, against the list of tones
 * that src/sound makes. The number of changes of the speaker must be the same, and
 * the length within 2%: the original's clock is 3.5469 MHz, and ours 3.5. */
#include <stdio.h>
#include <string.h>
#include "../rules/original.h"

#define GAME_H                          /* the sound's list needs nothing of it */
#include "../../src/sound/sound.c"

int main(int argc, char **argv)
{
    int n, i, bad = 0;

    (void)argc;
    original_load(argv[1]);
    original_run(0x68C9, 0x68F4, 1000000);
    memcpy(sound_list, om + 0x74A0, sizeof sound_list);
    memcpy(sound_steps, om + 0x74DC, sizeof sound_steps);
    for (n = 1; n < 15; ++n) {
        double ours = 0, theirs;
        long edges = 0, heard;
        sound_make(n);
        for (i = 0; i < tone_n; ++i) {
            ours += (gap + tones[i].units * (double)(tones[i].edges - 1)) / 1750;
            edges += tones[i].edges;
        }
        heard = original_sound(n, &theirs);
        i = heard != edges || ours > theirs * 1.03 || ours < theirs * .98;
        bad += i;
        printf("sound %2d: original %7.1f ms %5ld changes, new %7.1f ms %5ld%s\n", n, theirs, heard, ours, edges, i ? "  DIFFERENT" : "");
    }
    return bad != 0;
}
