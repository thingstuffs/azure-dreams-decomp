#include "town/scene/entry_requests.h"
#include "town/player/script_flags.h"
#include "town/scene.h"

/* Set the set's entry flag and return the result of the entry that matches the key. */
void *lookup_entry_value_and_set_flag(ScenePositionEntry *entries, SceneObjectSet *set, s32 lookup_key)
{
    s32 entry_index;

    entry_index = find_eight_byte_entry_or_assert(entries, lookup_key);
    set_script_flag_bit(set->entry_flag);
    return entries[entry_index].result;
}
