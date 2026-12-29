#include "common.h"
#include "town/shop.h"
#include "town/shop/storage_page.h"


/* Set the last page index for ten entries per page, using page zero for an empty group. */
void set_group_last_page_index(StoragePage *group) {
    s32 entry_count = group->count;

    if (entry_count != 0) {
        group->last = (entry_count - 1) / ITEM_MENU_PAGE_SIZE;
        return;
    }
    group->last = 0;
}
