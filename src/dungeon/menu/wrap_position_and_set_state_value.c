#include "common.h"
#include "dungeon/menu.h"
#include "dungeon/data.h"
#include "dungeon/menu/object_table_initialization_g00375.h"

/* Wraps the turn frame counter and sets the status label for the menu. */
void show_hud_status_label(char *label) {
    s32 turn_frames;
    s32 unused_turn_frames;
    DungeonMenuSetupBody *menu;

    menu = NODE_BODY(dungeon_menu_object);
    turn_frames = menu->turn_frames;
    unused_turn_frames = turn_frames;
    menu->turn_frames = (turn_frames % 32) + 0x20;
    menu->label_text = label;
}
