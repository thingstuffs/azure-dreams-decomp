#ifndef ENGINE_ENTITY_EFFECT_SLOTS_H
#define ENGINE_ENTITY_EFFECT_SLOTS_H

#include "common.h"

struct ActorRecord;
struct FamiliarRecord;

s16 get_entity_effect_value(struct FamiliarRecord *creature, s32 effect_id);
void end_actor_status_effects(struct ActorRecord *owner, s8 match_type);

#endif
