/* The same code as call_entry_has_bit_0, but it posts code 0x107 instead of 0x278. */
#include "town/shop/state.h"
#include "town/scene/entry_flag_queries.h"
#include "common.h"
#include "town/scene/flags.h"

/* Call func_80000B40 when the selected entry has bit 0 set. */
void post_code_107_if_entry_bit_0(s32 row, s32 column) {
    if (devkit_index_group_slot_ready_table[row][column].flags & 1) {
        func_80000B40(0x107);
    }
}
