#ifndef TOWN_PLAYER_STATE_FIELDS_H
#define TOWN_PLAYER_STATE_FIELDS_H

#include "common.h"

struct ObjectPosition;

s32 clamp_xy_and_stop_blocked_motion(struct ObjectPosition *position);
s32 clamp_moving_object_to_bounds(struct ObjectPosition *motion);

#endif
