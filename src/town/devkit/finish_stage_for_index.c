#include "town/devkit/stage_dispatch.h"
#include "common.h"
#include "town/scene/flags.h"
#include "town/shop/state.h"
#include "town/devkit.h"
#include "town/devkit/flag_test_imports.h"
#include "town/data.h"

extern DevkitFlagPair D_80700638[];
extern DevkitShopFlagLink D_80700650[3];

/* Clear the pending flags for the index's stage and return the follow-up handler's result. */
s32 finish_stage_for_index(s32 index) {
    if (test_indexed_flag(D_80700638[0].target) == 0 &&
        test_indexed_flag(0x278) != 0 &&
        test_flag_list_terminator(index) != 0) {
        if (test_indexed_flag(0x281) != 0) {
            clear_indexed_flag_bit_unless_index_one_80700d20(devkit_stage_clear_flag_0[0]);
            clear_indexed_flag_bit_unless_index_one_80700d20(devkit_stage_clear_flag_1[0]);
            clear_indexed_flag_bit_unless_index_one_80700d20(devkit_stage_clear_flag_2[0]);
            clear_indexed_flag_bit_unless_index_one_80700d20(0x281);
            clear_indexed_flag_bit_unless_index_one_80700d20(0x280);
            clear_indexed_flag_bit_unless_index_one_80700d20(0x278);
            return dispatch_first_rejected_entry();
        }

        if (test_indexed_flag(0x288) != 0) {
            set_linked_flag_80700cd0(D_80700650[index].first);
            clear_indexed_flag_bit_unless_index_one_80700d20(0x278);
            return dispatch_first_rejected_entry();
        }
    }

    trigger_selected_entry_operation(index, 0);
    return index;
}
