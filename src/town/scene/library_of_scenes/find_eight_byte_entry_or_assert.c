#include "shared/town_root.h"
#include "common.h"
#include "town/scene/position_entries.h"
#include "town/scene.h"

#include "modules/town_ovl_3fe0d0_p00.h"
#include "town/scene/entry_lookup_diagnostics.h"

/* Returns the index of the entry with this ID; if there is none, prints the assert message and calls assert_exit. */
s32 find_eight_byte_entry_or_assert(ScenePositionEntry *entries, s32 entry_id) {
    s32 entry_index;
    TownResourceContext **root;
    TownServiceTable *callbacks;

    entry_index = 0;
    if (entries[0].result != NULL) {
        while (1) {
            if (entries[entry_index].id == entry_id) {
                break;
            }
            entry_index += 1;
            if (entries[entry_index].result == NULL) {
                break;
            }
        }
        if (entries[entry_index].result != NULL) {
            return entry_index;
        }
    }
    root = &town_scene_root;
    callbacks = (*root)->services;
    callbacks->assert_printf(scene_entry_assert_format, scene_entry_assert_filename, 0x28);
    (*root)->services->assert_exit(1);
    return entry_index;
}
