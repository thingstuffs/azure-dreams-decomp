#include "common.h"
#include "dungeon/actor/state.h"
#include "dungeon/player/action_handlers_data.h"


/* Reset the record to PLAYER_STATE_FROG_LANDING with no landing frames due. */
void begin_player_frog_landing_state(ActorRecord *state, ObjectPosition *unused_position, struct SpriteFrameState *unused_sprite, struct ActorRecord *unused_actor) {
    state->action_id = PLAYER_STATE_FROG_LANDING;
    state->action_phase = 0;
    state->action_callback.handler = 0;
    state->action_work.player.input_flags &= ~PLAYER_LANDING_DUE;
}
