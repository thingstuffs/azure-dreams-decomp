#include "common.h"
#include "shared/game_state.h"
#include "dungeon/monster/beldo.h"


/* Resets global state fields and flags and loads the selected table entry. */
void reset_beldo_effect_state_for_entry(s32 entry_index) {
    GameState *state = GAME_STATE;

    state->log.head.cursor = 0;
    state->log.head.repeat = 0;
    state->log.head.length = 0;
    state->log.head.flags = (state->log.head.flags | 9) & 0xFFEF;
    state->log.data = (u8 *)(unsigned long)(u32)beldo_entry_log_script_pointers[entry_index];
}
