#include "common.h"
#include "town/shop.h"
#include "town/scene/shop_registration_data.h"

#include "town/scene.h"

/* Cache the second registration value and return the first. */
s32 cache_second_value_pair_and_return_first(void) {
    TownShopHandle *values;

    values = shop_scene_registration_handle;
    D_800189D4 = values->cached_value;
    return values->result_id;
}
