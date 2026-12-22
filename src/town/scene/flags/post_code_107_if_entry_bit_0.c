/* The same code as call_entry_has_bit_0, but it posts code 0x107 instead of 0x278. */
#include "town/shop/state.h"
#include "town/scene/entry_flag_queries.h"
#include "common.h"
#include "town/scene/flags.h"

/* Call func_80000B40 when the selected entry has bit 0 set. */
void post_code_107_if_entry_bit_0(s32 row, s32 column) {
    s32 entry_offset;

    entry_offset = (column * 8) + (row << 4);
    if (*(s32 *)&D_00000DC4[entry_offset] & 1) {
        func_80000B40(0x107);
    }
}
