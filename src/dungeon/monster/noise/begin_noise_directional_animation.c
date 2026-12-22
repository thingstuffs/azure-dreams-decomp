#include "engine/graphics/select_sprite_entry_api.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"
#include "dungeon/actor/state_ids.h"
#include "dungeon/monster/noise/begin_noise_directional_animation.h"
#include "shared/sprite_frame_state.h"

/*
 * Sets ACTOR_STATE_HOP_TO_TILE, clears its phase, sets action_count to two, and selects a camera-relative
 * eight-way entry from noise_hop_start_direction_frames.
 */
void begin_noise_directional_animation(ActorRecord *body, ObjectPosition *unused_position, SpriteFrameState *sprite, ActorRecord *actor) {
    body->action_id = ACTOR_STATE_HOP_TO_TILE;
    body->action_phase = 0;
    body->action_count = 2;
    sprite->frameTable = noise_hop_start_direction_frames;
    select_sprite_entry(sprite, noise_hop_start_direction_frames[VIEW_DIRECTION(actor->facing)], 0);
}
