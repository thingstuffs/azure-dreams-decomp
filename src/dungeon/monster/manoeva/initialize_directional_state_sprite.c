#include "shared/entity.h"
#include "common.h"
#include "engine/graphics/select_sprite_entry_api.h"
#include "shared/sprite_frame_state.h"
#include "shared/game_work.h"
#include "dungeon/monster/manoeva.h"
#include "dungeon/monster/manoeva/direction_frames.h"


struct SpriteFrameState;

// Initializes state and applies a table value selected by the combined indices.
void initialize_directional_state_sprite(ActorRecord *state, ObjectPosition *unused, SpriteFrameState *context, ActorRecord *indexSource) {
    state->action_id = 0x10;
    state->action_phase = 0;
    state->unk_9E = 3;
    context->frameTable = manoeva_initial_direction_frames;
    select_sprite_entry(context, manoeva_initial_direction_frames[((g_game_work.view.camera_rotation.parts.viewAngle + indexSource->facing + 0x100) >> 9) & 7], 0);
}
