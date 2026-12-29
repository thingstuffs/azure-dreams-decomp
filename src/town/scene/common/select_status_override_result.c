#include "town/scene/record_queries.h"
#include "common.h"
#include "town/scene.h"
#include "town/player/state.h"
#include "town/scene/flags.h"
#include "town/scene/motion.h"

#include "shared/object_node.h"
#include "town/scene/position_entries.h"

/* Returns the entry's response; once its flag is set, one of two status responses replaces it, according to the set's
 * flag. */
u8 *select_status_override_result(SceneObjectSet *set, s32 unused, s32 person_id)
{
    ScenePositionEntry *response_entries;
    void *result;

    response_entries = status_override_response_entries;
    result = update_entry_flags_and_get_response(response_entries, status_override_required_flags, set, person_id);
    if (resolve_entry_flag(response_entries, set, person_id) != 0) {
        if (get_script_flag_mask(set->entry_flag) != 0) {
            result = status_flag_set_response;
        } else {
            result = status_flag_clear_response;
        }
    }
    return result;
}
