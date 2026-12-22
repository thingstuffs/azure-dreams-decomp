/* The same code exists with step flag 0x1F9; this copy uses 0x107. */
#include "town/shop/state.h"
#include "common.h"
#include "town/scene/flags.h"
#include "town/shop.h"
#include "town/data.h"
#include "town/scene.h"

extern DevkitShopFlagLink D_00000DB4[];

/* Advance the shop entry at `index`: start its 0x107 step when eligible, otherwise just clear it. */
s32 advance_shop_entry_index_107(s32 index) {
    if (func_80000BE4(shop_entry_107_guard_flag[0]) == 0 &&
        func_80000BE4(0x107) != 0) {
        if (is_next_entry_zero_after_skipping_b(index) != 0) {
            func_80000B40(D_00000DB4[index].first);
            func_80000B90(0x107);
            return select_first_unmet_table_entry();
        }
        post_code_107_if_entry_bit_0(index, 0);
        return index;
    }
    post_code_107_if_entry_bit_0(index, 0);
    return index;
}
