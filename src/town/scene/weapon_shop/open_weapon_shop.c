#include "common.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"
#include "shared/town_dispatch_data.h"
#include "town/scene/hooks.h"
#include "town/data.h"
#include "town.h"
#include "town/shop/grid_menu.h"

/* Opens the weapon shop with its two goods, keeps the shop's node and returns it to the calling script. */
struct ObjectNodeHeader *open_weapon_shop(void) {

    init_weapon_shop_goods(&weapon_shop_registered_scene_entries);

    return weapon_shop_grid_handle =
               town_scene_root->services->open_shop(0, SHOP_PRICE_BUY, 2, weapon_shop_registered_scene_entries.entries);
}
