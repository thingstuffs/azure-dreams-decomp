#include "common.h"
#include "shared/game_state.h"
#include "dungeon/monster/ghosh.h"

/* Increment the indexed byte in the resident table. */
void increment_resident_table_byte(s32 record_offset) {
    ((u8 *)GAME_STATE + record_offset)[0x360C]++;
}
