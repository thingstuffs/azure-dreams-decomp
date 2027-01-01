#include "common.h"
#include "town/scene/entry_requests.h"
#include "shared/town_dispatch_data.h"
#include "town.h"
#include "town/scene.h"

/* Passes weapon_shop_registered_scene_entries to sell_flagged_entries_c. */
void sell_selected_weapon_shop_items(void) {
    sell_flagged_entries_c(weapon_shop_registered_scene_entries.entries);
}
