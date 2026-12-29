#include "town/devkit/shop_selection_data.h"
#include "common.h"
#include "town/devkit.h"
#include "town/devkit/state.h"
#include "town/devkit/flag_test_imports.h"


#include "shared/object_node.h"
#include "town/data.h"

/* Select the first unmarked row and report the shop state before and after selection. Load its scene data, run the
 * indexed operation and return the selected row. */
s32 select_flag_row_and_load_scene_data(void) {
    s32 selected_row;

    propagate_indexed_flag_pair(0);
    dev_report_kind_mode_sno(0);
    clear_three_flag_pairs();
    selected_row = advance_clear_flag_row();
    devkit_selected_shop_row_alias_0[0] = selected_row;
    devkit_shop_selection_alias_0[0] = get_devkit_guard_flag_pair_state(selected_row);
    update_combined_flag();
    dev_report_kind_mode_sno(0);
    load_scene_data_block(devkit_selected_shop_row_alias_1[0], devkit_shop_selection_alias_1[0]);
    invoke_indexed_runtime_operation(devkit_selected_shop_row_alias_2[0]);
    return devkit_selected_shop_row_alias_3[0];
}
