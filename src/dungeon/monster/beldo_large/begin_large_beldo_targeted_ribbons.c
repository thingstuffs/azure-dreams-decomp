#include "common.h"
#include "shared/entity.h"
#include "dungeon/actor/status.h"
#include "dungeon/monster/beldo_large.h"
#include "dungeon/actor.h"

/* Start Beldo's targeted ribbons action, advancing its status timers and using up one pending turn. */
void begin_large_beldo_targeted_ribbons(ActorRecord *body, ObjectPosition *unused_position,
                                        SpriteFrameState *unused_sprite, ActorRecord *actor) {
    actor->creature.movement_queue_state &= PATH_LENGTH_MASK;
    body->action_callback.handler = NULL;
    body->action_id = BELDO_LARGE_STATE_TARGETED_RIBBONS;
    body->action_phase = 0;
    advance_status_timers(actor);
    actor->creature.pending_turn_updates--;
}
