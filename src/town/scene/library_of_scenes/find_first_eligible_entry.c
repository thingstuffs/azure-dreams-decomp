#include "town/scene/record_actions.h"
#include "town/scene/flags.h"
#include "town/player/state.h"
#include "town/scene.h"

/* Copy, in this TOWN script module, of the module-0 helper find_eligible_entry (src/town/scene/find_eligible_entry.c). */

#include "town/data.h"

/* Return the first entry whose flag is clear and whose callback returns zero, rescanning while scene_entry_rescan_requested is set. */
s32 find_first_eligible_entry(SceneObjectSet *set, s32 unused_group_bits) {
    s32 entry_index;

    update_flag_dependencies_and_clear_sources(set->flag_dependencies, set->flag_dependency_count);
    do {
        scene_entry_rescan_requested = 0;
        entry_index = 0;
        while (get_script_flag_mask(set->choices.rows[entry_index].script_flag) != 0 ||
               set->choices.rows[entry_index].predicate(set, entry_index) != 0) {
            entry_index++;
        }
    } while (scene_entry_rescan_requested != 0);
    return entry_index;
}
