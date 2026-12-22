#ifndef TOWN_PLAYER_STATE_FIELDS_H
#define TOWN_PLAYER_STATE_FIELDS_H

#include "common.h"

struct ObjectPosition;

s32 update_object_and_clear_status_fields(struct ObjectPosition *position);
s32 update_state_when_active(struct ObjectPosition *motion);

#endif
