#include "common.h"
#include "shared/game_state.h"
#include "dungeon/monster/ghosh.h"

/* Return whether the byte at the given offset differs from the expected value. */
s32 check_boss_record_byte(s32 byte_offset, s32 expected_value) {
    return ((u8 *)GAME_STATE + byte_offset)[0x360C] != expected_value;
}
