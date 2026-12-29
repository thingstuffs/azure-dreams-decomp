#ifndef DUNGEON_EFFECT_FADING_MOTION_HELPERS_H
#define DUNGEON_EFFECT_FADING_MOTION_HELPERS_H

#include "common.h"

struct ActorRecord;
void apply_status_to_nearby_actors(s32 x, s32 y, struct ActorRecord *caster, s32 variant_or_duration);

#endif
