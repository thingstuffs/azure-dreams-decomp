#include "common.h"
#include "m2c_compat.h"
#include "town/data.h"

#include "town/scene.h"

#include "town/scene/active_object_records_g00710.h"

/* Save the shop result at +24 and return the ID at +20. */
s32 read_registered_entry_pair(void) {
    TownShopHandle *handle = (TownShopHandle *)scene_registered_entry_handle;

    D_80019544 = handle->unk_24;
    return handle->unk_20;
}
