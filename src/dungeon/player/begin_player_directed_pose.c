#include "dungeon/player.h"
#include "common.h"
#include "dungeon/player/action_handlers_data.h"

/* Starts the player state PLAYER_STATE_DIRECTED_POSE with a frame table and the index of its first frame. */
void begin_player_directed_pose(PlayerRecord *player, ObjectPosition *unused_position, SpriteFrameState *unused_2,
                                u8 *frames, s32 frame_index) {
    player->actor.action_id = PLAYER_STATE_DIRECTED_POSE;
    player->actor.action_phase = DIRECTED_POSE_TURN;
    player->actor.action_callback.handler = NULL;
    player->action_frames = frames;
    player->action_frame_index = frame_index;
}
