#include "common.h"
#include "town/scene/hooks.h"
#include "town/scene.h"

/* Pass the context and entry index to process_checked_entry. */
s32 forward_entry_index(SceneObjectSet *set, s32 entry_index) {
    return process_checked_entry(set, entry_index);
}
