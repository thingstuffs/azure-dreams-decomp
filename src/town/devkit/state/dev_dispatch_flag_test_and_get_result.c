#include "common.h"
#include "town/scene/flags.h"
#include "town/data.h"
#include "town/devkit/flag_test_imports.h"

#define CARRY 0
#define OVERFLOW(a) (0)

#include "town/devkit/state.h"
#include "town/devkit/work_trace_data.h"

/* Runs the flag test, stores and returns its result, and marks flgtst.c line 201. */
s32 dev_dispatch_flag_test_and_get_result(void) {
    s32 test_result;
    DevkitCachedServiceTable *callback_table;
    s32 *test_data = &devkit_overlay_work_record.kind;

    func_80700BC4(test_data[0]);
    dispatch_entry_flags_80700c54(0);
    grid_process_six_entry_pairs_a();
    test_result = func_80700E3C();
    callback_table = devkit_trace_methods;

    devkit_flag_test_result = test_result;
    callback_table->print(devkit_flag_test_location_format, devkit_flag_test_source_filename, 0xC9);
    func_80700BC4(test_data[0]);
    func_80701298(devkit_flag_test_result, D_807009B4);
    return devkit_flag_test_result;
}
