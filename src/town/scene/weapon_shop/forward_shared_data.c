#include "common.h"
#include "shared/town_dispatch_data.h"
#include "town/scene/hooks.h"
#include "town/scene.h"

/* Passes weapon_shop_registered_scene_entries to buy_flagged_entries_c. */
void buy_selected_weapon_shop_items(void) {
    buy_flagged_entries_c(&weapon_shop_registered_scene_entries);
}
