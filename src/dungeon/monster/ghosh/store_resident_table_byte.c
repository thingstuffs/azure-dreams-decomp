#include "common.h"
#include "shared/game_state.h"
#include "dungeon/monster/ghosh.h"

/* Stores a byte at the given offset in the resident byte table. */
void store_resident_table_byte(s32 offset, s32 value, s32 unused_2, s32 unused_3) {
    GAME_STATE->unk_360C[offset] = value;
}
