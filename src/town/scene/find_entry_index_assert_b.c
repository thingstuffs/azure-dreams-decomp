#include "shared/town_root.h"
#include "common.h"
#include "shared/town_event_state.h"
#include "town/scene.h"
#include "town/scene/entry_lookup_diagnostics.h"
#include "shared/record_ptrs.h"

/* Find the index of an entry by ID, reporting an error if it is missing. */
s32 find_entry_28_index_or_assert(s32 *entries, s32 entry_id) {
    s32 entry_index;

    for (entry_index = 0; entries[entry_index * 7 + 2] != 0; entry_index++) {
        if (entries[entry_index * 7] == entry_id) {
            break;
        }
    }

    if (entries[entry_index * 7 + 2] == 0) {
        void (*report_missing)();
        report_missing = town_scene_root->services->assert_printf;
        report_missing(&scene_entry_assert_format, &scene_entry_assert_filename, 0x37);
        town_scene_root->services->assert_exit(1);
    }
    return entry_index;
}
