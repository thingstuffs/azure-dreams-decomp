#include "shared/entity.h"
#include "common.h"
#include "engine/graphics/select_sprite_entry_api.h"
#include "shared/sprite_frame_state.h"
#include "shared/game_work.h"
#include "dungeon/monster/barong.h"
#include "dungeon/data.h"
#include "dungeon/actor/state_ids.h"

struct SpriteFrameState;

/* Start Barong's hop to a tile: show its jump start frames for its facing, squashed to three quarters of its height. */
void begin_barong_hop_to_tile(ActorRecord *body, ObjectPosition *unused_position, SpriteFrameState *sprite,
                              ActorRecord *actor) {
    body->action_id = ACTOR_STATE_HOP_TO_TILE;
    body->action_phase = ACTOR_HOP_TAKE_OFF;
    body->action_count = 2;
    SELECT_VIEW_FRAMES(sprite, barong_jump_start_frames, actor->creature.facing);
    sprite->scale_y = ONE * 3 / 4;
}
