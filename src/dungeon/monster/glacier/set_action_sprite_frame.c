#include "engine/graphics/select_sprite_entry_api.h"
#include "common.h"
#include "shared/sprite_frame_state.h"
#include "shared/game_work.h"
#include "dungeon/monster/glacier.h"
#include "dungeon/data.h"
#include "dungeon/actor/state_ids.h"


/* Initializes display state and selects a sprite frame from the combined facing angles. */
void set_action_sprite_frame(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    body->action_id = ACTOR_STATE_HOP_TO_TILE;
    body->action_phase = 0;
    sprite->scale_x = ONE * 5 / 4;
    sprite->scale_y = ONE * 3 / 4;
    SELECT_VIEW_FRAMES(sprite, glacier_hop_start_frames, actor->facing);
}
