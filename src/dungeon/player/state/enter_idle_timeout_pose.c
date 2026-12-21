#include "common.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "dungeon/player/state.h"
#include "engine/graphics.h"


/* Enters state 0x17, selects its directional animation, and resets state progress. */
void enter_idle_timeout_pose(ActorRecord *state, ObjectPosition *unused, SpriteFrameState *animation, ActorRecord *orientation) {
    u8 next_state = 0x17;

    if (state->action_id != next_state) {
        animation->frameTable = player_idle_timeout_direction_frames;
        set_sprite_animation_frame(animation, player_idle_timeout_direction_frames[((g_game_work.view.camera_rotation.parts.viewAngle + orientation->facing + 0x100)
            >> 9) & 7], 0, 1);
        g_dungeon_status.flags |= 0x100;
        state->action_id = next_state;
        state->action_phase = 0;
        state->unk_8C.handler = 0;
    }
}
