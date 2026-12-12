#include "common.h"
#include "m2c_compat.h"
#include "town/scene/object.h"
#include "town/data.h"

#include "town/scene/active_object_records_g00710.h"

/* Save the shop result at +24 and return the ID at +20. */
s32 cache_object_field_and_get_id(void) {
    TownShopHandle *handle = (TownShopHandle *)scene_registered_data_handle;

    D_80018BEC = handle->unk_24;
    return handle->unk_20;
}
