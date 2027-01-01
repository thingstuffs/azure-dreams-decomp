#include "modules/town_ovl_3ef1c8.h"
#include "town/scene/response_checks.h"
#include "town/scene/object.h"
#include "town/player/state.h"
#include "town/scene/flags.h"
#include "town/scene.h"

/* Above Z -47 with the set flag clear, return the height fallback. Otherwise look up the response and on repeats
 * choose by the set flag. */
u8 *select_object_response_by_status(SceneObjectSet *set, s32 entry_index, s32 person_id) {
    ScenePositionEntry *response_entries;
    void *result;
    s32 below_limit;
    s32 entry_flag_set;

    below_limit = is_scene_anchor_z_less_than_minus_47();
    if (below_limit != 0) {
        if (get_script_flag_mask(set->entry_flag) == 0) {
            return fur_shop_below_threshold_response;
        }
    }

    response_entries = fur_shop_entry_flag_response_entries;
    result = update_entry_flags_and_get_response(response_entries, fur_shop_override_required_flags, set, person_id);
    if (resolve_entry_flag(response_entries, set, person_id) != 0) {
        entry_flag_set = get_script_flag_mask(set->entry_flag);
        if (entry_flag_set == 0) {
            result = fur_shop_entry_flag_clear_response;
        } else {
            result = fur_shop_entry_flag_set_response;
        }
    }
    return result;
}
