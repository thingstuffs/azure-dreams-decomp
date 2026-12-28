#include "common.h"
#include "shared/entity.h"
#include "dungeon/actor/status.h"
#include "dungeon/monster/beldo_large.h"
#include "dungeon/actor.h"



/* Start Beldo's targeted ribbons action, advancing its status timers and using up one pending turn. */
void begin_large_beldo_targeted_ribbons(ActorRecord *entity, ObjectPosition *unused_position, SpriteFrameState *unused_sprite, ActorRecord *actor) {
    actor->creature.movement_queue_state &= PATH_LENGTH_MASK;
    entity->action_callback.handler = 0;
    entity->action_id = BELDO_LARGE_STATE_TARGETED_RIBBONS;
    entity->action_phase = 0;
    advance_status_timers(actor);
    actor->creature.pending_turn_updates--;
}
