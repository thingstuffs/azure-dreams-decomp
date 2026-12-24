#include "town/devkit/stage_dispatch.h"
#include "common.h"
#include "town/devkit.h"
#include "town/devkit/flag_test_imports.h"
#include "town/devkit/page_trace_methods_data.h"
#include "town/scene/list_setup.h"

/* Initializes flag-test state, emits a source mark, and returns the setup result. */
s32 dev_dispatch_flag_test_and_get_result_alt(void) {
    s32 *setup_context = &devkit_overlay_page.stage_kind;

    print_scene_sequence_number_sno(*setup_context);
    propagate_indexed_flag_pair(0);
    clear_six_flag_pairs();
    devkit_overlay_page.setup_result = advance_clear_flag_row();
    devkit_overlay_page.stage_trace->print(
        devkit_flag_test_trace_location_format, devkit_flag_test_trace_source_filename, 0xC9);
    devkit_overlay_page.stage_trace->flush(0);
    print_scene_sequence_number_sno(*setup_context);
    load_record_list_by_index(devkit_overlay_page.setup_result, devkit_overlay_page.setup_argument);
    return devkit_overlay_page.setup_result;
}
