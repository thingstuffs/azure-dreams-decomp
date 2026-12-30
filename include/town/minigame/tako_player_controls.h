#ifndef TOWN_MINIGAME_TAKO_PLAYER_CONTROLS_H
#define TOWN_MINIGAME_TAKO_PLAYER_CONTROLS_H
#include "town/player/record.h"
struct ObjectPosition;
struct SpriteFrameState;
/* The waiting player's input (a step up or down, or a timed action) and the return to standing. */

#include "common.h"
#include "shared/action_handler_tables_data.h"
#include "shared/game_work.h"
#include "shared/town_handler.h"

extern u8 *timed_action_direction_frames[];
extern u8 *slow_to_stop_direction_frames[];
#include "town/data.h"

void handle_player_up_down_and_cross_input(struct TownPlayerRecord *entity, struct ObjectPosition *position,
                                           struct SpriteFrameState *sprite);
void return_player_to_standing_on_timeout(struct TownPlayerRecord *player, struct ObjectPosition *position,
                                          struct SpriteFrameState *sprite);
struct SpriteFrameState;

#endif
