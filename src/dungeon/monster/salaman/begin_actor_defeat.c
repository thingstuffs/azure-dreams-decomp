#include "common.h"
#include "dungeon/actor/state.h"
#include "shared/actor_status_flags.h"
#include "dungeon/actor/state_ids.h"

/* Sets the actor's action to ACTOR_STATE_DEFEAT with a timer of 64, clears its phase and action handler, and updates its flags. */
void begin_salaman_defeat(ActorRecord *body, ObjectPosition *unused_position, SpriteFrameState *unused_sprite) {
    body->action_id = ACTOR_STATE_DEFEAT;
    body->action_timer = 64;
    body->action_phase = 0;
    body->action_callback.handler = NULL;
    body->creature.state_flags =
        (body->creature.state_flags | ACTOR_OUT_OF_ACTION) &
        ~(ACTOR_MP_EMPTY | ACTOR_BLIND | ACTOR_PARALYZED | ACTOR_ASLEEP | ACTOR_CONFUSED | ACTOR_ANGRY);
}
