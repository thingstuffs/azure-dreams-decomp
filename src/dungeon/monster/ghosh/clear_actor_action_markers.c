#include "dungeon/monster/ghosh.h"
#include "shared/actor_action_flags.h"

/* Cancels the actor's pending turns, ends its path choice and clears its pending action flag. */
void clear_actor_action_markers(ActorRecord *actor) {
    u8 queue_state;
    u16 action_flags;

    queue_state = actor->creature.movement_queue_state;
    action_flags = actor->creature.action_flags;
    actor->creature.pending_turn_updates = 0;
    actor->creature.movement_queue_state = queue_state & PATH_LENGTH_MASK;
    actor->creature.action_flags = action_flags & ACTOR_ACTION_CLEAR_PENDING_MASK;
}
