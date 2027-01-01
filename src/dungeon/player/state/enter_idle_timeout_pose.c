#include "common.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "dungeon/player/state.h"
#include "engine/graphics.h"
#include "dungeon/player/action_handlers_data.h"
#include "dungeon/player.h"

/* Enters PLAYER_STATE_IDLE_POSE, selects its directional animation, and resets state progress. */
void enter_idle_timeout_pose(ActorRecord *body, ObjectPosition *unused_position, SpriteFrameState *sprite,
                             ActorRecord *actor) {
    if (body->action_id != PLAYER_STATE_IDLE_POSE) {
        sprite->frameTable = player_idle_timeout_direction_frames;
        set_sprite_animation_frame(sprite, player_idle_timeout_direction_frames[VIEW_DIRECTION(actor->creature.facing)],
                                   0, PLAYER_SPRITE_SLOT);
        g_dungeon_status.flags |= 0x100;
        body->action_id = PLAYER_STATE_IDLE_POSE;
        body->action_phase = IDLE_POSE_WAIT_FRAMES;
        body->action_callback.handler = NULL;
    }
}
