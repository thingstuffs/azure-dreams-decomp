#include "common.h"
#include "town/scene.h"
#include "town/scene/captured_selection_data.h"
#include "town/devkit.h"

/* Captures a value and its associated result, applies both, and returns the stored value. */
s32 select_entry_and_run_setup(void) {
    s32 captured_value;

    propagate_indexed_flag_pair(0);
    process_table_pairs_one_three();
    captured_value = advance_clear_flag_row();
    scene_captured_value = captured_value;
    scene_captured_flags = get_selected_flag_state(captured_value);
    update_combined_flag();
    print_scene_sequence_number_sno(0);
    load_record_list_by_mode(scene_captured_value, scene_captured_flags);
    return scene_captured_value;
}
