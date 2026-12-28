#include "common.h"

#include "town/scene/entry_requests.h"
#include "town/player/script_flags.h"
#include "town/scene/flags.h"
#include "town/scene.h"

/* Return the state of the clear flag in the dependency row that the keyed entry selects. */
s32 resolve_entry_flag(void *entry_table, SceneObjectSet *set, s32 entry_key) {
    ScenePositionEntry *entries = entry_table;
    s32 flag_index;

    flag_index = entries[find_eight_byte_entry_or_assert(entries, entry_key)].selector;
    return get_script_flag_mask(set->flag_dependencies[flag_index].repeat_flag);
}
