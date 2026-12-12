#include "common.h"
#include "m2c_compat.h"
#include "dungeon/menu/state.h"
#include "dungeon/data.h"
#include "dungeon/menu/object_table_initialization_g00375.h"

/* Clears bit 0 of the flags in the current state record. */
void clear_dungeon_menu_flag(void) {
    DungeonMenuSetupBody *state;

    state = NODE_BODY(dungeon_menu_object);
    state->unk_54 = (s32) (state->unk_54 & ~1);
}
