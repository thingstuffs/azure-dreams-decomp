#include "dungeon/monster/ghosh.h"
#include "shared/actor_action_flags.h"

/* Clears the state byte and the high bits of the flags and status fields. */
void clear_actor_action_markers(ActorRecord *state) {
    u8 flags;
    u16 status;

    flags = state->movement_queue_state;
    status = state->action_flags;
    state->pending_turn_updates = 0;
    state->movement_queue_state = flags & 0x7F;
    state->action_flags = status & ACTOR_ACTION_CLEAR_PENDING_MASK;
}
