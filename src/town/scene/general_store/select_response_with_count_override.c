#include "modules/town_ovl_3ef1c8.h"
#include "town/scene/response_checks.h"
#include "town/scene/flags.h"

/*
 * Returns scene_result_fallback on the negative-threshold check; otherwise queries fur_shop_depth_override_response_entries with
 * fur_shop_override_required_flags and uses lookup overrides when the follow-up check succeeds.
 */
void *select_fur_shop_response_with_floor_override(struct SceneObjectSet *set, s32 check_value, s32 selector) {
    void *result;

    if (check_table_result_below_minus_47() != 0) {
        return &scene_result_fallback;
    }
    result = update_entry_flags_and_get_response(&fur_shop_depth_override_response_entries, fur_shop_override_required_flags, set, selector);
    if (resolve_entry_flag(&fur_shop_depth_override_response_entries, set, selector) != 0) {
        result = select_response_by_deepest_floor(set, check_value, selector);
    }
    return result;
}
