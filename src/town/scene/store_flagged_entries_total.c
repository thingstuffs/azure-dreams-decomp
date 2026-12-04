#include "common.h"
#include "shared/town_dispatch_data.h"
#include "town/scene.h"
#include "town/data.h"


/* Store the result of calling sum_flagged_terminated_entries on weapon_shop_registered_scene_entries. */
void store_flagged_entries_total(void) {
    town_stored_amount = sum_flagged_terminated_entries(&weapon_shop_registered_scene_entries, 0);
}
