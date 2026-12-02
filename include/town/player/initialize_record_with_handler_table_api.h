#ifndef TOWN_PLAYER_INITIALIZE_RECORD_WITH_HANDLER_TABLE_API_H
#define TOWN_PLAYER_INITIALIZE_RECORD_WITH_HANDLER_TABLE_API_H
struct TownPlayerRecord;
struct ObjectPosition;
struct SpriteFrameState;

#include "common.h"



void initialize_record_with_handler_table(struct TownPlayerRecord *record_arg, struct ObjectPosition *setup_value, struct SpriteFrameState *sprite);

#endif
