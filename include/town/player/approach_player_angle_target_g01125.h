#ifndef TOWN_PLAYER_APPROACH_PLAYER_ANGLE_TARGET_G01125_H
#define TOWN_PLAYER_APPROACH_PLAYER_ANGLE_TARGET_G01125_H
struct TownPlayerRecord;
/* Walk the player to a point offset from the target according to facing, then spend 16 ticks approaching the
 * target's X and Y. */

#include "common.h"
#include "sdk/libgte.h"
#include "shared/entity.h"




void walk_player_to_offset_point(struct TownPlayerRecord *player, ObjectPosition *position);
void walk_player_to_target_point(struct TownPlayerRecord *player, ObjectPosition *position);
void player_no_op(void);
s16 approach_scalar_target(s32 divisor, s16 current, s16 target);

#endif
