#include "common.h"
#include "town/data.h"
#include "town/devkit/flag_test_imports.h"

#define CARRY 0
#define OVERFLOW(a) (0)

#include "town/devkit/state.h"
#include "town/devkit/work_trace_data.h"
#include "town/devkit.h"

/* Runs the flag test, stores and returns its result, and marks flgtst.c line 201. */
s32 dev_dispatch_flag_test_and_get_result(void) {
    s32 test_result;
    DevkitCachedServiceTable *callback_table;
    s32 *overlay_kind = &devkit_overlay_work_record.kind;

    dev_report_kind_mode_sno(overlay_kind[0]);
    propagate_indexed_flag_pair(0);
    clear_six_flag_pairs();
    test_result = advance_clear_flag_row();
    callback_table = devkit_trace_methods;

    devkit_flag_test_result = test_result;
    callback_table->print(devkit_flag_test_location_format, devkit_flag_test_source_filename, 0xC9);
    dev_report_kind_mode_sno(overlay_kind[0]);
    bind_scene_rows_by_index_and_remap_ids(devkit_flag_test_result, devkit_flag_test_setup_argument);
    return devkit_flag_test_result;
}
