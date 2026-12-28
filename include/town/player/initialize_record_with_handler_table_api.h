#ifndef TOWN_PLAYER_INITIALIZE_RECORD_WITH_HANDLER_TABLE_API_H
#define TOWN_PLAYER_INITIALIZE_RECORD_WITH_HANDLER_TABLE_API_H
struct TownPlayerRecord;
struct ObjectPosition;
struct SpriteFrameState;

#include "common.h"



void stand_player_and_schedule_mode_dispatch(struct TownPlayerRecord *record_arg, struct ObjectPosition *setup_value, struct SpriteFrameState *sprite);

#endif
