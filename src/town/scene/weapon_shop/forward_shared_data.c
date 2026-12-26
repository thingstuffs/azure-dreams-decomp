#include "common.h"
#include "shared/town_dispatch_data.h"
#include "town/scene/hooks.h"
#include "town/scene.h"

/* Passes weapon_shop_registered_scene_entries to process_flagged_entries_mode_append. */
void forward_shared_data(void) {
    process_flagged_entries_mode_append(&weapon_shop_registered_scene_entries);
}
