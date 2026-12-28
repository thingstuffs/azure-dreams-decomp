#include "common.h"
#include "shared/entity.h"

#include "modules/dungeon_ovl_cb9000.h"
#include "shared/actor_property_flags.h"
#include "engine/texture.h"

/* The place in actor_effect_color_targets for the element of an actor (ACTOR_ELEMENT_MASK): 0 none, 1 fire, 2 wind,
 * 3 water. */
s32 get_actor_element_index(ActorRecord *actor) {
    u8 lookup_table[8] = { 0, 1, 3, 3, 2, 2, 2, 2 };

    return lookup_table[actor->creature.property_flags & ACTOR_ELEMENT_MASK];
}
