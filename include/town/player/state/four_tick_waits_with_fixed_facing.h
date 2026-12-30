#ifndef TOWN_PLAYER_STATE_FOUR_TICK_WAITS_WITH_FIXED_FACING_H
#define TOWN_PLAYER_STATE_FOUR_TICK_WAITS_WITH_FIXED_FACING_H
struct TownPlayerRecord;
struct ObjectPosition;
/* Stop the player facing zero or half a turn and wait four ticks before resuming dispatch. */

#include "common.h"
#include "shared/position_views.h"
#include "shared/town_handler_entries.h"
#include "shared/town_object.h"
#include "shared/town_handler.h"
#include "town/player/object/entity_record_fields.h"

#include "town/player/action_reset_data.h"

void start_facing_zero_four_tick_player_wait(struct TownPlayerRecord *player, struct ObjectPosition *position,
                                             struct SpriteFrameState *sprite);
void start_half_turn_four_tick_player_wait(struct TownPlayerRecord *player, struct ObjectPosition *position,
                                           struct SpriteFrameState *sprite);

#endif
