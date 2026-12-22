#include "shared/town_object.h"
#include "town/player/record.h"
#ifndef TOWN_PLAYER_TARGET_MOTION_G00547_H
#define TOWN_PLAYER_TARGET_MOTION_G00547_H
struct ObjectPosition;
struct TownObjectRecord;
/* Move player motion toward target coordinates. */

#include "common.h"
#include "shared/position_views.h"

extern s32 player_target_position[];

/* Functions defined in this file. */
void move_player_toward_target(TownPlayerRecord *player, struct ObjectPosition *motion);
void approach_player_target_position(TownPlayerRecord *player, struct ObjectPosition *motion);

struct SpriteFrameState;


#endif
