#include "common.h"
#include "engine/graphics/select_sprite_entry_api.h"
#include "shared/sprite_frame_state.h"
#include "shared/game_work.h"
#include "shared/entity.h"
#include "dungeon/monster/baloon.h"
#include "dungeon/actor/state_ids.h"

typedef struct S_80047784 S_80047784;

struct SpriteFrameState;

/* Initializes state and configures the target using an angle-indexed table entry. */
void start_baloon_facing_pose(ActorRecord *body, ObjectPosition *unused_position, SpriteFrameState *sprite, ActorRecord *actor) {
    body->action_id = ACTOR_STATE_HOP_TO_TILE;
    body->action_phase = 0;
    sprite->frameTable = baloon_hop_start_direction_frames;
    select_sprite_entry(sprite, baloon_hop_start_direction_frames[VIEW_DIRECTION(actor->facing)],
        0);
    body->tail.scratch.baloon.timer = 0;
}
