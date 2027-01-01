#include "common.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"
#include "town/scene.h"
#include "town/scene/entry_lookup_diagnostics.h"
#include "town/scene/position_entries.h"

/* Looks up an entry of a table by its number; a number that is missing stops the game with an assert. The name of this
 * file is the developers' own: the assert prints it. */

/* Returns the index of the entry with this ID; if there is none, prints the assert message and calls assert_exit. */
s32 find_eight_byte_entry_or_assert(ScenePositionEntry *entries, s32 entry_id) {
    s32 entry_index;
    TownResourceContext **root;
    TownServiceTable *callbacks;

    entry_index = 0;
    if (entries[0].response != NULL) {
        while (1) {
            if (entries[entry_index].response_key == entry_id) {
                break;
            }
            entry_index += 1;
            if (entries[entry_index].response == NULL) {
                break;
            }
        }
        if (entries[entry_index].response != NULL) {
            return entry_index;
        }
    }
    root = &town_scene_root;
    callbacks = (*root)->services;
    callbacks->assert_printf(scene_entry_assert_format, scene_entry_assert_filename, 0x28);
    (*root)->services->assert_exit(1);
    return entry_index;
}

/* Find the index of an entry by ID, reporting an error if it is missing. */
s32 find_entry_28_index_or_assert(s32 *entries, s32 entry_id) {
    s32 entry_index;

    for (entry_index = 0; entries[entry_index * 7 + 2] != 0; entry_index++) {
        if (entries[entry_index * 7] == entry_id) {
            break;
        }
    }

    if (entries[entry_index * 7 + 2] == 0) {
        town_scene_root->services->assert_printf(scene_entry_assert_format, scene_entry_assert_filename, 0x37);
        town_scene_root->services->assert_exit(1);
    }
    return entry_index;
}
