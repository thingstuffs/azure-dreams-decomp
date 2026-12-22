#include "common.h"
#include "town/scene/object.h"
#include "town/data.h"

#include "town/scene/active_object_records_g00710.h"

/* Save the shop result at +24 and return the ID at +20. */
s32 cache_object_field_and_get_id(void) {
    TownShopHandle *handle = (TownShopHandle *)scene_registered_data_handle;

    weapon_shop_cached_value = handle->cached_value;
    return handle->result_id;
}
