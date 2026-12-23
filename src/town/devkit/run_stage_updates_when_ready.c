#include "town/devkit/stage_dispatch.h"
#include "common.h"
#include "town/shop/state.h"
#include "town/scene.h"
#include "town/devkit.h"
#include "town/devkit/list_methods_data.h"
#include "town/devkit/flag_test_imports.h"
#include "town/data.h"

/* When the two queries and the entry check pass, run the stage updates and return the handler's result. */
s32 run_stage_updates_when_ready(s32 entry_index) {
    if (!test_linked_flag_80701134(devkit_flag_id_pairs[0][1]) &&
        test_linked_flag_80701134(0x152) &&
        is_next_entry_zero_after_skipping_80700ce8(entry_index)) {
        set_indexed_flag_bit_unless(devkit_stage_ready_flags[entry_index * 2]);
        clear_indexed_flag_bit_unless(0x152);
        return func_80700E3C();
    }

    grid_run_bit_set_operation_a(entry_index, 0);
    return entry_index;
}
