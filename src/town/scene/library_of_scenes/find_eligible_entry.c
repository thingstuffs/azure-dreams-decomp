#include "town/data.h"
#include "common.h"
#include "town/scene.h"
#include "town/player/script_flags.h"
#include "town/scene/entry_requests.h"

/* Return the first choice whose flag is clear and whose predicate returns zero. */
s32 find_eligible_entry(SceneObjectSet *set)
{
    s32 entry_index;

    update_flag_dependencies_and_clear_sources(set->flag_dependencies, set->flag_dependency_count);
    do {
        town_map_rescan_requested = 0;
        entry_index = 0;
        while (get_script_flag_mask(set->choices.rows[entry_index].script_flag) != 0 ||
               set->choices.rows[entry_index].predicate(set, entry_index) != 0) {
            entry_index++;
        }
    } while (town_map_rescan_requested != 0);
    return entry_index;
}
