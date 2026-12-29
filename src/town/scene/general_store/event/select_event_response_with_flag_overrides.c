#include "modules/town_ovl_3ef1c8.h"
#include "town/scene/response_checks.h"
#include "town/player/state.h"
#include "town/scene.h"
#include "town/scene/flags.h"

/* Selects event response data, using progress-based dialogue overrides when the object's flag is set. */
void *select_event_response_with_flag_overrides(struct SceneObjectSet *set, s32 entry_index, s32 person_id) {
    void *default_result;
    void *result;

    if (is_scene_anchor_z_below_minus_47() != 0) {
        return scene_result_fallback;
    }
    default_result = update_entry_flags_and_get_response(fur_shop_flag_override_response_entries, fur_shop_override_required_flags, set, person_id);
    result = default_result;
    if (resolve_entry_flag(fur_shop_flag_override_response_entries, set, person_id) != 0) {
        if (get_script_flag_mask(set->entry_flag) != 0) {
            result = select_response_by_deepest_floor(set, entry_index, person_id);
        } else {
            result = fur_shop_unflagged_override_response;
        }
    }
    return result;
}
