#include "common.h"
#include "dungeon/menu/state.h"
#include "dungeon/data.h"
#include "dungeon/menu/object_table_initialization_g00375.h"

/* Clears bit 0 of the flags in the current state record. */
void clear_dungeon_menu_flag(void) {
    DungeonMenuSetupBody *menu;

    menu = NODE_BODY(dungeon_menu_object);
    menu->target_display_flags &= ~HUD_DISPLAY_VISIBLE_BIT;
}
