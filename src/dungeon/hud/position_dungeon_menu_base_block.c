#include "common.h"
#include "dungeon/menu.h"
#include "dungeon/hud/display_setup.h"

/* Places the first block of the menu: x -34, or -140 for the alternate place. */
void position_dungeon_menu_base_block(MenuTableSetup *setup, s32 alternate_position) {
    if (alternate_position != 0) {
        setup->blocks->fields.x = -140;
    } else {
        setup->blocks->fields.x = -34;
    }
    setup->blocks->fields.y = -82;
    setup->blocks->fields.depth = 512;
}
