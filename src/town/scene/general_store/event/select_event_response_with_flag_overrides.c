#include "modules/town_ovl_3ef1c8.h"
#include "town/scene/response_checks.h"
#include "town/player/state.h"
#include "town/scene.h"
#include "town/scene/flags.h"

/* Selects event response data, using progress-based dialogue overrides when the object's flag is set. */
void *select_event_response_with_flag_overrides(struct SceneObjectSet *set, s32 check_value, s32 selector) {
    void *default_result;
    void *result;

    if (check_table_result_below_minus_47() != 0) {
        return &scene_result_fallback;
    }
    default_result = update_entry_flags_and_get_response(&fur_shop_flag_override_response_entries, fur_shop_override_required_flags, set, selector);
    result = default_result;
    if (resolve_entry_flag(&fur_shop_flag_override_response_entries, set, selector) != 0) {
        if (get_script_flag_mask(set->entry_flag) != 0) {
            result = select_response_by_deepest_floor(set, check_value, selector);
        } else {
            result = &fur_shop_unflagged_override_response;
        }
    }
    return result;
}
