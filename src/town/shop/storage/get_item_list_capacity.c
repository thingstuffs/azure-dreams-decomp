#include "common.h"
#include "town/shop.h"

/* In mode 1 return the storage capacity for the current home rank. Otherwise return 20. */
s32 get_item_list_capacity(s32 mode) {
    if (mode != ITEM_MOVE_MENU_STORAGE) {
        return CARRIED_ITEM_COUNT;
    }
    return get_storage_capacity_by_home_rank();
}
