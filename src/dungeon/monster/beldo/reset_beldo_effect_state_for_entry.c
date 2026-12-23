#include "common.h"
#include "shared/game_state.h"
#include "dungeon/monster/beldo.h"
#include "shared/action_log_codes.h"


/* Resets global state fields and flags and loads the selected table entry. */
void reset_beldo_effect_state_for_entry(s32 entry_index) {
    GameState *state = GAME_STATE;

    state->log.head.cursor = 0;
    state->log.head.repeat = 0;
    state->log.head.length = 0;
    state->log.head.flags = (state->log.head.flags | (LOG_SCRIPTED_SCENE | LOG_PLAYBACK)) & ~LOG_SCRIPT_ENDED;
    state->log.data = beldo_entry_log_script_pointers[entry_index];
}
