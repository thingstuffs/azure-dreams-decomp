#include "common.h"
#include "town.h"
#include "town/scene/entry_flag_queries.h"
#include "shared/town_building_ids.h"

/* Test the requested building when the scene scans its choices. */
s32 is_hospital_built(struct SceneObjectSet *unused_0, s32 unused_1) {
    return is_building_in_slot_first_byte(TOWN_BUILDING_HOSPITAL);
}
