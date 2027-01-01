#include "common.h"
#include "engine/graphics/select_sprite_entry_api.h"
#include "shared/sprite_frame_state.h"
#include "shared/game_work.h"
#include "shared/entity.h"
#include "dungeon/monster/baloon.h"
#include "dungeon/actor/state_ids.h"

struct SpriteFrameState;

/* Starts Baloon's hop to a tile with the takeoff frames for its facing. */
void begin_baloon_hop_to_tile(ActorRecord *body, ObjectPosition *unused_position, SpriteFrameState *sprite,
                              ActorRecord *actor) {
    body->action_id = ACTOR_STATE_HOP_TO_TILE;
    body->action_phase = ACTOR_HOP_TAKE_OFF;
    SELECT_VIEW_FRAMES(sprite, baloon_hop_start_direction_frames, actor->creature.facing);
    body->tail.scratch.baloon.timer = 0;
}
