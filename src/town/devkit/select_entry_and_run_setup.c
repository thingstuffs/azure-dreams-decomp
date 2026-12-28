#include "common.h"
#include "town/scene.h"
#include "town/scene/captured_selection_data.h"
#include "town/devkit.h"

/* Picks the next clear flag row, loads the scene record list that matches it and returns the value from
 * advance_clear_flag_row. */
s32 select_devkit_flag_row_and_load_records(void) {
    s32 captured_value;

    propagate_indexed_flag_pair(0);
    process_table_pairs_one_three();
    captured_value = advance_clear_flag_row();
    scene_captured_entry_index = captured_value;
    scene_captured_mode = get_devkit_guard_flag_pair_state(captured_value);
    update_combined_flag();
    print_selection_trace(0);
    load_record_list_by_mode(scene_captured_entry_index, scene_captured_mode);
    return scene_captured_entry_index;
}
