#include "common.h"
#include "dungeon/menu/state.h"
#include "dungeon/data.h"
#include "dungeon/menu/object_table_initialization_g00375.h"

/* Sets the low flag bit when the state check field is zero. */
void set_dungeon_menu_flag_if_idle(void) {
    DungeonMenuSetupBody *state;

    state = NODE_BODY(dungeon_menu_object);
    if (state->switched_off == 0) {
        state->target_display_flags |= 1;
    }
}
