#include "town/devkit/page_trace_methods_data.h"
#include "common.h"
#include "m2c_compat.h"
#include "shared/town_pointees.h"
#include "town/devkit.h"

typedef struct S_808B3620_4 {
    u8 pad_00[0x64];
    M2C_UNK (*unk_64)(u8 *, u8 *, s32);   /* printf-style trace hook */
} S_808B3620_4;   /* *(volatile void **)(D_A0700000 + 0xF58) in dev_copy_overlay_work_and_trace_48 */


   /* held_arg0 in dev_copy_overlay_work_and_trace_48 */

typedef struct S_808B3620_3 {
    u8 pad_00[0x6C];
    M2C_UNK (*unk_6C)(s32);
} S_808B3620_3;   /* *(volatile void **)(D_A0700000 + 0xF58) in dev_copy_overlay_work_and_trace_48 */

extern u8 devkit_overlay_page[];

/* The 0x34-byte overlay work block; gcc copies it with a 16-byte block-move loop plus one word. */
typedef struct OverlayWork {
    s32 words[13];
} OverlayWork;

/* Copies the incoming overlay state to the devkit overlay page and logs the kind from both copies. */
void dev_copy_overlay_work_and_trace_48(s8 *overlay_state) {
    s8 *kind_format;
    OverlayWork *p = (OverlayWork *)overlay_state;

    *(OverlayWork *)(devkit_overlay_page + 0xF40) = *p;
    kind_format = devkit_overlay_page + 0x144;
    ((S_808B3620_4 *)(*(void **)(devkit_overlay_page + 0xF58)))->unk_64(kind_format, devkit_page_ov_work_source_kind_label, p->words[2]);
    ((S_808B3620_4 *)(*(void **)(devkit_overlay_page + 0xF58)))->unk_64(kind_format, devkit_page_ov_work_target_kind_label, *(s32 *)(devkit_overlay_page + 0xF48));
    ((S_808B3620_4 *)(*(void **)(devkit_overlay_page + 0xF58)))->unk_64(devkit_page_ov_work_location_format, devkit_page_ov_work_source_filename, 0x30);
    ((S_808B3620_3 *)(*(void **)(devkit_overlay_page + 0xF58)))->unk_6C(0);
}
