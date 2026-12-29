#include "common.h"
#include "engine/util.h"
#include "shared/game_state.h"

/* ORs 3 into the indexed two-bit field if the flag's low 16 bits are nonzero, otherwise 1. */
void set_packed_2bit_flag(s32 field_index, s32 flag) {
    GameState *game = GAME_STATE;
    s32 byte_index = (s16)field_index >> 2;
    u8 old_byte = game->catalog_flags[byte_index];
    u16 shift = (field_index & 3) * 2;

    game->catalog_flags[byte_index] = old_byte | (((s16)flag != CATALOG_MARK_AVAILABLE ? 3 : 1) << shift);
}
