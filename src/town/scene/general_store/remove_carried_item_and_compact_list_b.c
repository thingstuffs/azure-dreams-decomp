#include "town/scene/entry_requests.h"
#include "town/scene/common/carried_item_list.h"
#include "town/scene.h"

/* The placed slot helper consumes only a0; the other registers are unused. */
void remove_carried_item_and_compact_list_b(s32 slot_index) {
    release_lshop_entry(slot_index);
    compact_lshop_entry_list();
}
