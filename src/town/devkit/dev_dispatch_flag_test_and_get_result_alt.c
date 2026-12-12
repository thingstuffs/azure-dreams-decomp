#include "town/devkit/stage_dispatch.h"
#include "common.h"
#include "town/scene/flags.h"
#include "town/devkit.h"
#include "town/devkit/flag_test_imports.h"

#include "town/devkit/page_trace_methods_data.h"

/* Initializes flag-test state, emits a source mark, and returns the setup result. */
s32 dev_dispatch_flag_test_and_get_result_alt(void) {
    s32 *setup_context = (s32 *)(devkit_overlay_page + 0xB40);

    func_807001B4(*setup_context);
    dispatch_entry_flags_a0700244(0);
    func_80700488();
    *(s32 *)(devkit_overlay_page + 0x9D4) = func_8070042C();
    (*(DevkitPageTraceMethods **)(devkit_overlay_page + 0xB50))->print(
        devkit_flag_test_trace_location_format, devkit_flag_test_trace_source_filename, 0xC9);
    (*(DevkitPageTraceMethods **)(devkit_overlay_page + 0xB50))->flush(0);
    func_807001B4(*setup_context);
    func_807008D0(*(s32 *)(devkit_overlay_page + 0x9D4), *(s32 *)(devkit_overlay_page + 0x9D8));
    return *(s32 *)(devkit_overlay_page + 0x9D4);
}
