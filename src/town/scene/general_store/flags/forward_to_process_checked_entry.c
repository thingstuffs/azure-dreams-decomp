#include "modules/town_ovl_3ef1c8.h"
#include "town/scene.h"

/* Passes context and entry_index to process_checked_entry. */
s32 forward_to_process_checked_entry(SceneObjectSet *set, s32 entry_index) {
    return process_checked_entry(set, entry_index);
}
