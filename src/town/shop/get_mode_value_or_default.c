#include "common.h"
#include "town/shop.h"

/* Return the computed value for mode 1 or 0x14 for other modes. */
s32 get_item_list_capacity(s32 mode) {
    if (mode != 1) {
        return 0x14;
    }
    return get_storage_capacity_by_home_rank();
}
