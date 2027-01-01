#include "modules/town_ovl_3ef1c8.h"
#include "town/scene/response_checks.h"
#include "town/scene/flags.h"

/*
 * Returns scene_result_fallback on the negative-threshold check; otherwise queries fur_shop_depth_override_response_entries with
 * fur_shop_override_required_flags and uses lookup overrides when the follow-up check succeeds.
 */
u8 *select_fur_shop_response_with_floor_override(struct SceneObjectSet *set, s32 entry_index, s32 person_id) {
    void *result;

    if (is_scene_anchor_z_less_than_minus_47() != 0) {
        return scene_result_fallback;
    }
    result = update_entry_flags_and_get_response(fur_shop_depth_override_response_entries,
                                                 fur_shop_override_required_flags, set, person_id);
    if (resolve_entry_flag(fur_shop_depth_override_response_entries, set, person_id) != 0) {
        result = select_response_by_deepest_floor(set, entry_index, person_id);
    }
    return result;
}
