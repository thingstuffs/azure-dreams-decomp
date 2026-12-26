#include "common.h"
#include "town/scene/resource.h"

/* Calls reserve_twch_load for IDs 6 and 3. */
void reserve_movie_resources_for_ids_6_and_3(s32 unused_0, s32 unused_1, s32 unused_2, s32 unused_3) {
    reserve_twch_load(6);
    reserve_twch_load(3);
}
