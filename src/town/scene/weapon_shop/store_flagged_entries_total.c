#include "common.h"
#include "shared/town_dispatch_data.h"
#include "town/scene.h"
#include "town/data.h"
#include "town/shop/grid_menu.h"


/* Store the total of the flagged weapon-shop entries and return it to the calling script. */
s32 store_flagged_entries_total(void) {
    return town_stored_amount = sum_flagged_terminated_entries(weapon_shop_registered_scene_entries.entries,
                                                               SHOP_PRICE_BUY);
}
