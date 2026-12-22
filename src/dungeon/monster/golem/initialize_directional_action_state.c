#include "common.h"
#include "shared/entity.h"
#include "dungeon/monster/golem.h"
#include "dungeon/actor/state_ids.h"


/* Set the action to ACTOR_STATE_HOP_TO_TILE and its phase to zero. */
void initialize_directional_action_state(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    body->action_id = ACTOR_STATE_HOP_TO_TILE;
    body->action_phase = 0;
}
