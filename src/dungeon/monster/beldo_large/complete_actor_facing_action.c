#include "common.h"
#include "shared/entity.h"
#include "dungeon/actor/status.h"
#include "dungeon/monster/beldo_large.h"
#include "dungeon/actor.h"



/* Reset the entity state, clear the target flag, and decrement its counter. */
void complete_actor_facing_action(ActorRecord *entity, ObjectPosition *unused_position, SpriteFrameState *unused_sprite, ActorRecord *actor) {
    actor->movement_queue_state &= PATH_LENGTH_MASK;
    entity->action_callback.handler = 0;
    entity->action_id = BELDO_LARGE_STATE_TARGETED_RIBBONS;
    entity->action_phase = 0;
    advance_status_timers(actor);
    actor->pending_turn_updates--;
}
