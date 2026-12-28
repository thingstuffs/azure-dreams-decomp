#include "common.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "dungeon/player/state.h"
#include "engine/graphics.h"
#include "dungeon/player/action_handlers_data.h"


/* Enters PLAYER_STATE_IDLE_POSE, selects its directional animation, and resets state progress. */
void enter_idle_timeout_pose(ActorRecord *state, ObjectPosition *unused_position, SpriteFrameState *animation, ActorRecord *orientation) {
    if (state->action_id != PLAYER_STATE_IDLE_POSE) {
        animation->frameTable = player_idle_timeout_direction_frames;
        set_sprite_animation_frame(animation, player_idle_timeout_direction_frames[VIEW_DIRECTION(orientation->creature.facing)], 0, 1);
        g_dungeon_status.flags |= 0x100;
        state->action_id = PLAYER_STATE_IDLE_POSE;
        state->action_phase = 0;
        state->action_callback.handler = 0;
    }
}
