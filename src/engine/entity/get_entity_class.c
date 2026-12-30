#include "shared/actor_property_flags.h"
#include "common.h"

#include "slus/data.h"
#include "engine/entity.h"
#include "shared/entity.h"

/* Returns 0 unless ACTOR_BASE_PLAYER_SIDE is set; else the class of the elements shared with the species' stats, or
 * of the actor's first element: 1 fire, 2 water, 3 wind. */
s32 get_entity_class(ActorRecord *actor)
{
    s32 property_flags = actor->creature.property_flags;
    s32 class_id = 0;

    if (property_flags & ACTOR_BASE_PLAYER_SIDE) {
        s32 entity_id = actor->creature.species;
        EntityInitialStats *stats;
        s32 shared_flags;
        s32 class_bits;

        stats = &initialStatsTable[entity_id];
        shared_flags = stats->flags & property_flags;
        class_bits = shared_flags & ACTOR_ELEMENT_MASK;

        if (class_bits != 0) {
            /* The shared element bits, 1 to 7, choose the class. */
            u8 *class_table = entity_class_lookup;
            class_id = class_table[class_bits];
        } else if (property_flags & ACTOR_ELEMENT_FIRE) {
            class_id = 1;
        } else if (property_flags & ACTOR_ELEMENT_WATER) {
            class_id = 2;
        } else if (property_flags & ACTOR_ELEMENT_WIND) {
            class_id = 3;
        }
    }

    return class_id;
}
