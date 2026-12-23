#include "dungeon/monster/ghosh.h"
#include "shared/actor_action_flags.h"

/* Clears the state byte and the high bits of the flags and status fields. */
void clear_actor_action_markers(ActorRecord *actor) {
    u8 flags;
    u16 status;

    flags = actor->movement_queue_state;
    status = actor->action_flags;
    actor->pending_turn_updates = 0;
    actor->movement_queue_state = flags & PATH_LENGTH_MASK;
    actor->action_flags = status & ACTOR_ACTION_CLEAR_PENDING_MASK;
}
