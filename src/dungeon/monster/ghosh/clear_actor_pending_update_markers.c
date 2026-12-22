#include "common.h"
#include "dungeon/monster/ghosh.h"
#include "shared/actor_action_flags.h"

/* Clear the state byte and the high bits of the two flag fields. */
void clear_actor_pending_update_markers(ActorRecord *state) {
    state->pending_turn_updates = 0;
    state->movement_queue_state &= 0x7F;
    state->action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
}
