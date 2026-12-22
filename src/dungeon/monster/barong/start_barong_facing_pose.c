#include "shared/entity.h"
#include "common.h"
#include "engine/graphics/select_sprite_entry_api.h"
#include "shared/sprite_frame_state.h"
#include "shared/game_work.h"
#include "dungeon/monster/barong.h"
#include "dungeon/data.h"
#include "dungeon/actor/state_ids.h"

struct SpriteFrameState;

/* Initialize state and configure the object using the direction lookup table. */
void start_barong_facing_pose(ActorRecord *body, ObjectPosition *unused_position, SpriteFrameState *sprite, ActorRecord *actor) {
    body->action_id = ACTOR_STATE_HOP_TO_TILE;
    body->action_phase = 0;
    body->action_count = 2;
    sprite->frameTable = barong_jump_start_frames;
    select_sprite_entry(sprite,
                  barong_jump_start_frames[VIEW_DIRECTION(actor->facing)],
                  0);
    sprite->scale_y = 0xC00;
}
