#ifndef TOWN_PLAYER_APPROACH_PLAYER_ANGLE_TARGET_G01125_H
#define TOWN_PLAYER_APPROACH_PLAYER_ANGLE_TARGET_G01125_H
struct TownPlayerRecord;
/* Approach player angle target. Shared declarations. */

#include "common.h"
#include "sdk/libgte.h"
#include "shared/entity.h"



/* Registered code-address alias for update_player_countdown_values. */

/* Shared import declarations; data casts preserve each measured view. */


/* Functions defined in this file. */
void approach_player_angle_target(struct TownPlayerRecord *player, ObjectPosition *position);
void update_player_countdown_values(struct TownPlayerRecord *player, ObjectPosition *position);
void player_no_op(void);
s16 approach_scalar_target(s32 divisor, s16 current, s16 target);

#endif
