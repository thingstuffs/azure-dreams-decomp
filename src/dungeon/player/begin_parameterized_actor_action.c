#include "dungeon/player.h"
#include "common.h"
#include "dungeon/player/action_handlers_data.h"

/* Initializes object state PLAYER_STATE_DIRECTED_POSE with the supplied word and halfword values. */
void begin_parameterized_actor_action(void *object_data, ObjectPosition *unused_position, SpriteFrameState *unused_2, void *word_value, s32 halfword_value) {
    PlayerRecord *player = (PlayerRecord *)object_data;

    player->actor.action_id = PLAYER_STATE_DIRECTED_POSE;
    player->actor.action_phase = 0;
    player->actor.action_callback.handler = 0;
    player->action_frames = word_value;
    player->action_frame_index = halfword_value;
}
