#include "common.h"
#include "town/shop/state.h"
#include "town/scene.h"
#include "town/scene/flags.h"
#include "town/devkit/flag_test_imports.h"
#include "town/devkit/runtime_callback_owner_data.h"
#include "town/scene/entry_flag_queries.h"

/* Finalize the index, or return the selected entry callback result after cleanup. */
s32 clear_flags_and_dispatch_rejected_entry(s32 index) {
    if ((test_linked_flag_80000c6c(devkit_low_scene_flag_pairs[0][1]) == 0) && (test_linked_flag_80000c6c(0x278U) != 0)
        && (is_next_entry_zero_after_skipping(index) != 0)) {
        if (test_linked_flag_80000c6c(0x281U) != 0) {
            clear_indexed_flag_80000C18(devkit_low_gated_entry_codes[2].code);
            clear_indexed_flag_80000C18(devkit_low_gated_entry_codes[3].code);
            clear_indexed_flag_80000C18(devkit_low_gated_entry_codes[4].code);
            clear_indexed_flag_80000C18(0x281U);
            clear_indexed_flag_80000C18(0x280U);
            clear_indexed_flag_80000C18(0x278U);
            return dispatch_first_rejected_entry_b();
        }
        if (test_linked_flag_80000c6c(0x288U) != 0) {
            set_indexed_flag_80000BC8(devkit_low_gated_entry_codes[index].code);
            clear_indexed_flag_80000C18(0x278U);
            return dispatch_first_rejected_entry_b();
        }
    }
    func_80000858(index, 0);
    return index;
}

