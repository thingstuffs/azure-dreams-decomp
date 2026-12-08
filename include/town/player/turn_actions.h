#ifndef TOWN_PLAYER_TURN_ACTIONS_H
#define TOWN_PLAYER_TURN_ACTIONS_H
struct TownPlayerRecord;

#include "common.h"
#include "shared/town_object.h"

void init_quarter_turn_motion_action(struct TownPlayerRecord *object, struct ObjectPosition *unused_position, struct SpriteFrameState *sprite);
void init_half_turn_motion_action(struct TownPlayerRecord *object, struct ObjectPosition *unused_position, struct SpriteFrameState *sprite);
void init_three_quarter_turn_motion_action(struct TownPlayerRecord *object, struct ObjectPosition *unused_position, struct SpriteFrameState *sprite);
void init_object_countdown_action(struct TownPlayerRecord *object, struct ObjectPosition *unused_position, struct SpriteFrameState *sprite);

#endif
