#include "common.h"
#include "town/shop/item.h"

/* Returns zero without reading or changing state. */
s32 item_menu_return_zero(void) {
    return ITEM_REQUEST_KEEP_OPEN;
}
