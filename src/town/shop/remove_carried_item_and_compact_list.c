#include "town/scene/common/carried_item_list.h"
#include "common.h"

/* This function is a second copy of remove_carried_item_and_compact_list_b. */

/* Release the object in the given slot and compact the slot list. */
#include "town/scene/entry_requests.h"

void remove_carried_item_and_compact_list(s32 slotIndex) {
    release_lshop_entry(slotIndex);
    compact_lshop_entry_list();
}
