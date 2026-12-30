#ifndef TOWN_PLAYER_BICYCLE_START_PLAYER_BICYCLE_RIDE_H
#define TOWN_PLAYER_BICYCLE_START_PLAYER_BICYCLE_RIDE_H

struct SpriteFrameState;

#include "town/player/record.h"
#include "town/player/overlay_height_data.h"
/* The player's bicycle ride frames and the routines that put the player on the bicycle. */

#include "common.h"
#include "shared/town_handler.h"
#include "shared/entity.h"

#include "engine/node.h"

extern u8 bicycle_ride_direction_frames[];

void install_player_bicycle_handlers(struct TownPlayerRecord *player, struct ObjectPosition *unused_position,
                                     struct SpriteFrameState *sprite);
void start_player_bicycle_ride(void);

#endif
