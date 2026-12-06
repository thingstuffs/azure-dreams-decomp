#include "common.h"
#include "town/shop/item.h"
#include "town.h"

extern void *copy_item_entry_to_slot();

/* set_item_w0: Packs four item parameter bytes and dispatches according to slot availability. */
void *set_item_w0(s8 item_byte_0, s8 item_byte_1, s8 item_byte_2, s8 item_byte_3) {
    s8 item_bytes[4];
    s32 slot;
    void *result;
    s8 *item_bytes_ptr;

    slot = get_item_chk();
    item_bytes_ptr = item_bytes;
    if (slot == -1) {
        result = 0;
    } else {
        item_bytes[0] = item_byte_0;
        item_bytes[1] = item_byte_1;
        item_bytes[2] = item_byte_2;
        item_bytes[3] = item_byte_3;
        result = copy_item_entry_to_slot(slot, item_bytes_ptr);
    }
    return result;
}
