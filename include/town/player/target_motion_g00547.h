#include "shared/fixed_vector.h"
#include "shared/town_object.h"
#include "town/player/record.h"
#ifndef TOWN_PLAYER_TARGET_MOTION_G00547_H
#define TOWN_PLAYER_TARGET_MOTION_G00547_H
struct ObjectPosition;
struct TownObjectRecord;
/* Ease to the target height, then spin toward the target X and Y before falling. */

#include "common.h"
#include "shared/position_views.h"

extern FixedVector3 player_target_position;

void move_player_toward_target(TownPlayerRecord *player, struct ObjectPosition *motion);
void approach_player_target_position(TownPlayerRecord *player, struct ObjectPosition *motion);

struct SpriteFrameState;


#endif
