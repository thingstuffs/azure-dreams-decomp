#include "shared/entity.h"
#include "common.h"
#include "engine/graphics/select_sprite_entry_api.h"
#include "shared/sprite_frame_state.h"
#include "shared/game_work.h"
#include "dungeon/monster/barong.h"
#include "dungeon/data.h"

struct SpriteFrameState;

/* Initialize state and configure the object using the direction lookup table. */
void start_barong_facing_pose(ActorRecord *state, ObjectPosition *unused, SpriteFrameState *object, ActorRecord *angle_source) {
    state->action_id = 0x10;
    state->action_phase = 0;
    state->unk_9E = 2;
    object->frameTable = barong_jump_start_frames;
    select_sprite_entry(object,
                  barong_jump_start_frames[((g_game_work.view.camera_rotation.parts.viewAngle + angle_source->facing + 0x100) >> 9) & 7],
                  0);
    object->scale_y = 0xC00;
}
