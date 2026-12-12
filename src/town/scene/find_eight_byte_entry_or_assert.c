#include "shared/town_root.h"
#include "common.h"
#include "m2c_compat.h"
#include "town/scene/position_entries.h"
#include "town/scene.h"

#include "modules/town_ovl_3fe0d0_p00.h"
extern s32 scene_entry_assert_format[];
extern s32 scene_entry_assert_filename[];

/* Finds an entry by ID and invokes error callbacks if it is missing. */
s32 find_eight_byte_entry_or_assert(ScenePositionEntry *entries, s32 entry_id) {
    s32 entry_index;
    Rec_D_80016000 **root;
    TownServiceTable *callbacks;

    entry_index = 0;
    if (entries[0].result != 0) {
        while (1) {
            if (entries[entry_index].id == entry_id) {
                break;
            }
            entry_index += 1;
            if (entries[entry_index].result == 0) {
                break;
            }
        }
        if (entries[entry_index].result != 0) {
            return entry_index;
        }
    }
    root = &((TownResidentPage *)D_80010000)->scene_root;
    callbacks = (*root)->services;
    callbacks->callback_168(scene_entry_assert_format, scene_entry_assert_filename, 0x28);
    (*root)->services->callback_174(1);
    return entry_index;
}
