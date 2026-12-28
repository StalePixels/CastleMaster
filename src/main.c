/* Start-up, then the game, for ever. */
#include <stdint.h>
#include <arch/zxn.h>
#include <intrinsic.h>

#include "game.h"

int main(void)
{
    intrinsic_di();
    ZXN_NEXTREG(REG_TURBO_MODE, 0x03);      /* 28 MHz */
    sp_far8(boot_run, SPO_PAGE_BOOT);
    load_group(GROUP_PANEL);
    load_group(GROUP_FRAME);
    system_start();
    pause_left = 150;                       /* the loading screen stays a moment */
    while (pause_left && !keys_read())
        ;
    ZXN_NEXTREG(0x69, 0x00);
    map_files();
    load_palette(SET_PANEL, RPC_SELECT_LAYER_2_PALETTE_0);
    load_palette(SET_PANEL, RPC_SELECT_SPRITES_PALETTE_0);
    map_game();
    PANEL(art_load);
    PANEL(panel_first);
    sound_start();
    ZXN_NEXTREG(0x69, 0x80);
    for (;;)
        play();
}
