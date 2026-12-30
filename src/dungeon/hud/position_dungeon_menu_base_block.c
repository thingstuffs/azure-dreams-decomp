#include "common.h"
#include "dungeon/menu.h"
#include "dungeon/hud/display_setup.h"


/* Places the first block of the menu: x -0x22, or -0x8C for the alternate place. */
void position_dungeon_menu_base_block(MenuTableSetup *setup, s32 alternate_position) {
    if (alternate_position != 0) {
        setup->blocks->fields.x = -0x8C;
    } else {
        setup->blocks->fields.x = -0x22;
    }
    setup->blocks->fields.y = -0x52;
    setup->blocks->fields.depth = 0x200;
}
