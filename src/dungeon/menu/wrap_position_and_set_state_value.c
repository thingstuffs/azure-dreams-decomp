#include "common.h"
#include "m2c_compat.h"
#include "dungeon/menu.h"
#include "dungeon/data.h"
#include "dungeon/menu/object_table_initialization_g00375.h"

/* Wraps the turn frame counter and sets the status label for the menu. */
void wrap_position_and_set_state_value(char *label) {
    s32 position;
    s32 adjusted_position;
    DungeonMenuSetupBody *state;

    state = NODE_BODY(dungeon_menu_object);
    position = state->turn_frames;
    adjusted_position = position;
    state->turn_frames = (s32) ((position % 32) + 0x20);
    state->label_text = label;
}
