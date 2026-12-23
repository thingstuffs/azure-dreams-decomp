/* The same code exists with step flag 0x1F9; this copy uses 0x278. */
#include "town/scene/flag_list.h"
#include "common.h"
#include "town/shop/state.h"
#include "town/scene.h"
#include "town/shop.h"
#include "town/devkit/flag_test_imports.h"




/* Advance the shop entry at `index`: start its 0x278 step when eligible, otherwise just clear it. */
s32 advance_shop_entry_index_278(s32 index) {
    if (test_linked_flag_80000c6c(shop_entry_278_guard_flag[0]) == 0 &&
        test_linked_flag_80000c6c(0x278) != 0) {
        if (is_next_entry_zero_after_skipping(index) != 0) {
            set_indexed_flag_80000BC8(scene_flag_list_links[index].first);
            clear_indexed_flag_80000C18(0x278);
            return dispatch_first_rejected_entry_b();
        }
        func_80000858(index, 0);
        return index;
    }
    func_80000858(index, 0);
    return index;
}
