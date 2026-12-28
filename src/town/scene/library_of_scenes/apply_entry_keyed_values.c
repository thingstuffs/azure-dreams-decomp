#include "common.h"

#include "town/scene/entry_requests.h"
#include "town/scene/flags.h"
#include "town/scene.h"

/*
 * Finds the eight-byte entry by key, uses its selector to index the resource table, and submits
 * the first three halfwords to update_dependent_script_flags.
 */
void update_script_flags_by_key(ScenePositionEntry *entryTable, SceneObjectSet *resource, s32 entryKey) {
    s32 selector;

    selector = entryTable[find_eight_byte_entry_or_assert(entryTable, entryKey)].selector;
    update_dependent_script_flags(resource->flag_dependencies[selector].source_flag, resource->flag_dependencies[selector].repeat_flag, resource->flag_dependencies[selector].target_flag);
}
