#include "town/shop/object/lshop_g00008.h"
#include "common.h"

/* This function is a second copy of refresh_lshop_entry_list. */

/* Release the object in the given slot and compact the slot list. */
#include "town/scene/entry_requests.h"

void select_handler_by_state_code_0x798(s32 slotIndex) {
    func_80016D08(slotIndex);
    func_80016D7C();
}
