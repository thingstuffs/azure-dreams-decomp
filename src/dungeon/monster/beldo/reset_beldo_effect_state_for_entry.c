#include "common.h"
#include "shared/game_state.h"
#include "dungeon/monster/beldo.h"

extern s32 D_80173F84[];

/* Resets global state fields and flags and loads the selected table entry. */
void reset_beldo_effect_state_for_entry(s32 entry_index) {
    GameState *state = GAME_STATE;

    state->log.head.cursor = 0;
    state->log.head.repeat = 0;
    state->log.head.length = 0;
    state->log.head.flags = (state->log.head.flags | 9) & 0xFFEF;
    state->log.data = (u8 *)(unsigned long)(u32)D_80173F84[entry_index];
}
