#include "shared/town_root.h"
#include "common.h"
#include "m2c_compat.h"
#include "shared/town_event_state.h"
#include "town/scene.h"

typedef struct S_800195B8_0 {
    s32 unk_00;
} S_800195B8_0;






extern s32 scene_entry_assert_format[];
extern s32 scene_entry_assert_filename[];

/* Find the index of an entry by ID, reporting an error if it is missing. */
s32 find_entry_28_index_or_assert(void *entries, s32 entry_id) {
    s32 entry_index;

    for (entry_index = 0; ((TownEventEntryValueView *)(((entry_index * 0x1C) + entries)))->value != 0; entry_index++) {
        if (((S_800195B8_0 *)((((entry_index * 8) - entry_index) * 4) + entries))->unk_00 == entry_id) {
            break;
        }
    }

    if (((TownEventEntryValueView *)(((((entry_index * 8) - entry_index) * 4) + entries)))->value == 0) {
        TownResidentPage *page = (TownResidentPage *)0x80010000;
        int (*report_missing)();
        report_missing = page->scene_root->services->callback_168;
        report_missing(&scene_entry_assert_format, &scene_entry_assert_filename, 0x37);
        page->scene_root->services->callback_174(1);
    }
    return entry_index;
}
