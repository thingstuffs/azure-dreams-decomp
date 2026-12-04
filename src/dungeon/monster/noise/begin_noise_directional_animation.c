#include "engine/graphics/select_sprite_entry_api.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"
#include "dungeon/monster/noise/begin_noise_directional_animation.h"
#include "shared/sprite_frame_state.h"

/*
 * Sets action state 0x10, clears its tick, sets field 0x9E to two, and selects a camera-relative
 * eight-way entry from noise_hop_start_direction_frames.
 */
void begin_noise_directional_animation(ActorRecord *state, ObjectPosition *unused, SpriteFrameState *context, ActorRecord *source) {
    state->action_id = 0x10;
    state->action_phase = 0;
    state->unk_9E = 2;
    context->frameTable = noise_hop_start_direction_frames;
    select_sprite_entry(context, noise_hop_start_direction_frames[((g_game_work.view.camera_rotation.parts.viewAngle + source->facing + 0x100) >> 9) & 7], 0);
}
