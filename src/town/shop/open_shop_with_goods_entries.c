#include "common.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"
#include "town/shop.h"
#include "town/scene/active_object_records_g00710.h"

/* Build the goods entries, open the shop and return its handle. */
ObjectNodeHeader *open_shop_with_goods_entries(void) {
    clear_bytes(shop_scene_goods_entries, 0x100);
    build_shop_goods_entries(shop_scene_goods_entries);
    return shop_scene_registration_handle =
               town_scene_root->services->open_shop(0, SHOP_PRICE_BUY, 1, shop_scene_goods_entries);
}
