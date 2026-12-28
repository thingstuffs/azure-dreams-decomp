/* The experience an actor needs for a level. */
#include "common.h"
#include "engine/entity.h"

/* Look up a signed table value using the entry byte field plus an index offset. */
s32 lookup_level_experience_threshold(ActorRecord *actor, s16 index_offset) {
    return entity_level_thresholds[actor->creature.level + index_offset];
}
