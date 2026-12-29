#include "common.h"
#include "shared/game_state.h"
#include "dungeon/monster/ghosh.h"

/* Store the low byte of the value in the four-byte game-state table at offset 0x360C. */
void store_resident_table_byte(s32 offset, s32 value) {
    GAME_STATE->unk_360C[offset] = value;
}
