#include "common.h"
#include "engine/entity.h"

/* Return the cumulative experience threshold at the actor's level plus the offset. */
s32 lookup_level_experience_threshold(ActorRecord *actor, s16 index_offset) {
    return entity_level_thresholds[actor->creature.level + index_offset];
}
