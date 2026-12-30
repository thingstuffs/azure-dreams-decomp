#ifndef TOWN_PLAYER_STAND_PLAYER_AND_SCHEDULE_MODE_DISPATCH_H
#define TOWN_PLAYER_STAND_PLAYER_AND_SCHEDULE_MODE_DISPATCH_H
struct TownPlayerRecord;
struct ObjectPosition;
struct SpriteFrameState;

#include "common.h"

void stand_player_and_schedule_mode_dispatch(struct TownPlayerRecord *player, struct ObjectPosition *position,
                                             struct SpriteFrameState *sprite);

#endif
