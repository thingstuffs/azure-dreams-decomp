#include "common.h"
#include "shared/entity.h"
#include "dungeon/monster/golem.h"
#include "dungeon/actor/state_ids.h"

/* Set the action to ACTOR_STATE_HOP_TO_TILE and its phase to zero. */
void begin_golem_hop_to_tile(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                             ActorRecord *actor) {
    body->action_id = ACTOR_STATE_HOP_TO_TILE;
    body->action_phase = ACTOR_HOP_TAKE_OFF;
}
