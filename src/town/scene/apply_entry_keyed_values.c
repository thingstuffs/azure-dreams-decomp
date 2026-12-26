#include "common.h"

#include "town/scene/entry_requests.h"
#include "town/scene/flags.h"
#include "town/scene.h"

/*
 * Finds the eight-byte entry by key, uses its selector to index the resource table, and submits
 * the first three halfwords to update_dependent_entry_ids.
 */
void apply_entry_keyed_values(ScenePositionEntry *entryTable, SceneObjectSet *resource, s32 entryKey) {
    s32 selector;

    selector = entryTable[find_eight_byte_entry_or_assert(entryTable, entryKey)].selector;
    update_dependent_entry_ids(resource->flag_dependencies[selector].source_flag, resource->flag_dependencies[selector].clear_flag, resource->flag_dependencies[selector].target_flag);
}
