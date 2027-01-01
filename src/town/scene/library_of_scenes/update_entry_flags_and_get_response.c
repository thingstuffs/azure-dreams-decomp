#include "common.h"
#include "town/player.h"
#include "town/player/script_flags.h"
#include "town/scene/flags.h"
#include "town/scene/position_entries.h"
#include "town/scene/entry_requests.h"
#include "town/scene/motion.h"
#include "town/scene.h"

/* Returns the result of the entry for the selection, updating its dependent flags and setting the set's flag when all
 * required flags pass. */
u8 *update_entry_flags_and_get_response(ScenePositionEntry *entries, s16 *required_flags, SceneObjectSet *set,
                                        s32 selection) {
    s32 entry_index;
    s32 selector;

    entry_index = find_eight_byte_entry_or_assert(entries, selection);
    selector = entries[entry_index].flag_row_index;
    update_dependent_script_flags(set->flag_dependencies[selector].source_flag,
                                  set->flag_dependencies[selector].repeat_flag,
                                  set->flag_dependencies[selector].target_flag);

    if (required_flags != NULL && are_all_script_flags_set(required_flags) != 0) {
        set_script_flag_bit(set->entry_flag);
    }

    return entries[entry_index].response;
}
