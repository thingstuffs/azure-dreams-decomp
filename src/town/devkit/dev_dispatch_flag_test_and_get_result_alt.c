#include "town/devkit/stage_dispatch.h"
#include "common.h"
#include "town/scene/flags.h"
#include "town/devkit.h"
#include "town/devkit/flag_test_imports.h"

#include "town/devkit/page_trace_methods_data.h"

/* Initializes flag-test state, emits a source mark, and returns the setup result. */
s32 dev_dispatch_flag_test_and_get_result_alt(void) {
    s32 *setup_context = &devkit_overlay_page.stage_kind;

    func_807001B4(*setup_context);
    dispatch_entry_flags_a0700244(0);
    func_80700488();
    devkit_overlay_page.setup_result = func_8070042C();
    devkit_overlay_page.stage_trace->print(
        devkit_flag_test_trace_location_format, devkit_flag_test_trace_source_filename, 0xC9);
    devkit_overlay_page.stage_trace->flush(0);
    func_807001B4(*setup_context);
    func_807008D0(devkit_overlay_page.setup_result, devkit_overlay_page.setup_argument);
    return devkit_overlay_page.setup_result;
}
