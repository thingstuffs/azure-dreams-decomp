#ifndef TOWN_PLAYER_STATE_UPDATE_G00548_H
#define TOWN_PLAYER_STATE_UPDATE_G00548_H
#include "town/player/record.h"
struct ObjectPosition;
struct SpriteFrameState;
/* Advance and update the player state. */

#include "common.h"
#include "shared/action_handler_tables_data.h"
#include "shared/game_work.h"
#include "shared/town_handler.h"

typedef struct {
    s32 unk0;
    void *sub_callback;
    u16 unk8;
    s16 timer;
    u8 padC[4];
    s16 facing;
} Entity;


extern u8 *timed_action_direction_frames[];
extern u8 *slow_to_stop_direction_frames[];
#include "town/data.h"

void handle_player_up_down_and_cross_input(struct TownPlayerRecord *entity, struct ObjectPosition *position, struct SpriteFrameState *sprite);
void return_player_to_standing_on_timeout(struct TownPlayerRecord *player, struct ObjectPosition *position, struct SpriteFrameState *sprite);
struct SpriteFrameState;

#endif
