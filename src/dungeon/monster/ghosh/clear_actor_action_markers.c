#include "dungeon/monster/ghosh.h"
#include "shared/actor_action_flags.h"

/* Cancels the actor's pending turns, ends its path choice and clears its pending action flag. */
void clear_actor_action_markers(ActorRecord *actor) {
    u8 flags;
    u16 status;

    flags = actor->creature.movement_queue_state;
    status = actor->creature.action_flags;
    actor->creature.pending_turn_updates = 0;
    actor->creature.movement_queue_state = flags & PATH_LENGTH_MASK;
    actor->creature.action_flags = status & ACTOR_ACTION_CLEAR_PENDING_MASK;
}
