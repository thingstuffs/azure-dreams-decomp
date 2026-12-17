#ifndef DUNGEON_EFFECT_FADING_MOTION_HELPERS_H
#define DUNGEON_EFFECT_FADING_MOTION_HELPERS_H

#include "common.h"

struct ActorRecord;
void apply_status_to_nearby_actors(s32 x, s32 y, struct ActorRecord *caster, s32 flags);

static __inline__ s32 first_delta_s32_s32(s32 end, s32 start);

#endif
