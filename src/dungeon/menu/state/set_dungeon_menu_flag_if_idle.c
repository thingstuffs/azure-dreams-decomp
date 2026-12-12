#include "common.h"
#include "m2c_compat.h"
#include "dungeon/menu/state.h"
#include "dungeon/data.h"
#include "dungeon/menu/object_table_initialization_g00375.h"

/* Sets the low flag bit when the state check field is zero. */
void set_dungeon_menu_flag_if_idle(void) {
    DungeonMenuSetupBody *state;

    state = NODE_BODY(dungeon_menu_object);
    if (state->unk_5C == 0) {
        state->unk_54 = (s32) (state->unk_54 | 1);
    }
}
