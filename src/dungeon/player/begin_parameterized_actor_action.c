#include "dungeon/player.h"
#include "common.h"

/* Initializes object state 0x2E with the supplied word and halfword values. */
void begin_parameterized_actor_action(void *object_data, ObjectPosition *unused_1, void *unused_2, void *word_value, s32 halfword_value) {
    PlayerRecord *player = (PlayerRecord *)object_data;

    player->actor.action_id = 0x2E;
    player->actor.action_phase = 0;
    player->actor.unk_8C.handler = 0;
    player->action_frames = word_value;
    player->action_frame_index = halfword_value;
}
