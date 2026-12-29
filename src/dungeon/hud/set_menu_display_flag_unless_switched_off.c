#include "common.h"
#include "dungeon/menu/state.h"
#include "dungeon/data.h"
#include "dungeon/menu/object_table_initialization_g00375.h"

/* Set bit 0 of the target display flags unless the menu is switched off. */
void set_menu_display_flag_unless_switched_off(void) {
    DungeonMenuSetupBody *menu;

    menu = NODE_BODY(dungeon_menu_object);
    if (menu->switched_off == 0) {
        menu->target_display_flags |= HUD_DISPLAY_VISIBLE_BIT;
    }
}
