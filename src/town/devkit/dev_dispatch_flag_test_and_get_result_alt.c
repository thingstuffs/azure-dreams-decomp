#include "town/devkit/stage_dispatch.h"
#include "common.h"
#include "town/scene/flags.h"
#include "town/devkit.h"
#include "town/devkit/flag_test_imports.h"

typedef struct S_808B94E0_1 {
    u8 pad_00[0x64];
    s32 (*unk_64)(s32, s32, s32);
} S_808B94E0_1;   /* *(void **)(D_A0700000 + 0xB50) in dev_dispatch_flag_test_and_get_result_alt */


typedef struct S_808B94E0_0 {
    u8 pad_00[0x6C];
    s32 (*unk_6C)(s32);
} S_808B94E0_0;   /* *(s32 *)(D_A0700000 + 0xB50) in dev_dispatch_flag_test_and_get_result_alt */
extern u8 devkit_overlay_page[];

/* Initializes flag-test state, emits a source mark, and returns the setup result. */
s32 dev_dispatch_flag_test_and_get_result_alt(void) {
    s32 *setup_context = (s32 *)(devkit_overlay_page + 0xB40);

    func_807001B4(*setup_context);
    dispatch_entry_flags_a0700244(0);
    func_80700488();
    *(s32 *)(devkit_overlay_page + 0x9D4) = func_8070042C();
    ((S_808B94E0_1 *)(*(void **)(devkit_overlay_page + 0xB50)))->unk_64(
        (s32)devkit_flag_test_trace_location_format, (s32)devkit_flag_test_trace_source_filename, 0xC9);
    ((S_808B94E0_0 *)(*(s32 *)(devkit_overlay_page + 0xB50)))->unk_6C(0);
    func_807001B4(*setup_context);
    func_807008D0(*(s32 *)(devkit_overlay_page + 0x9D4), *(s32 *)(devkit_overlay_page + 0x9D8));
    return *(s32 *)(devkit_overlay_page + 0x9D4);
}
