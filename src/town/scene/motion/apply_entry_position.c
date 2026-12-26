#include "common.h"
#include "town/player.h"
#include "town/player/script_flags.h"
#include "town/scene/flags.h"
#include "town/scene/position_entries.h"
#include "town/scene/entry_requests.h"
#include "town/scene/motion.h"
#include "town/scene.h"

/* Applies the selected entry's position and returns its result. */
void *apply_entry_position(ScenePositionEntry *entries, s16 *required_flags, SceneObjectSet *set, s32 selection)
{
    s32 entry_index;
    s32 selector;

    entry_index = find_eight_byte_entry_or_assert(entries, selection);
    selector = entries[entry_index].selector;
    update_dependent_entry_ids(set->flag_dependencies[selector].source_flag, set->flag_dependencies[selector].clear_flag, set->flag_dependencies[selector].target_flag);

    if (required_flags != NULL && all_entries_pass_check(required_flags) != 0) {
        set_script_flag_bit(set->entry_flag);
    }

    return entries[entry_index].result;
}
