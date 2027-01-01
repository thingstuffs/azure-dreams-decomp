#include "common.h"
#include "town/scene/position_entries.h"
#include "town/scene/flags.h"
#include "town/player/state.h"
#include "town/scene.h"

/* A copy of resolve_entry_flag that tests the target_flag of the dependency instead of its repeat_flag. */

/* Return the target flag mask for the dependency selected by the keyed entry. */
s32 query_referenced_flag_for_table_entry(ScenePositionEntry *entry_table, SceneObjectSet *set, s32 entry_key) {
    return get_script_flag_mask(
        set->flag_dependencies[entry_table[find_eight_byte_entry_or_assert(entry_table, entry_key)].flag_row_index]
            .target_flag);
}
