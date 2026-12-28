#include "common.h"
#include "town.h"
#include "town/scene/entry_flag_queries.h"

/* Test the requested building when the scene scans its choices. */
s32 has_fixed_town_pair_entry(struct SceneObjectSet *unused_0, s32 unused_1) {
    return is_building_in_slot_first_byte(0x10);
}
