#include "common.h"
#include "town/scene/entry_requests.h"
#include "shared/town_dispatch_data.h"
#include "town.h"
#include "town/scene.h"


/* Passes weapon_shop_registered_scene_entries to process_flagged_entries_after_header. */
void dispatch_scene_entry_table(void) {
    process_flagged_entries_after_header(weapon_shop_registered_scene_entries.entries);
}
