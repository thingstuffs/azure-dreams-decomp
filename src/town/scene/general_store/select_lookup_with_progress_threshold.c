#include "modules/town_ovl_3ef1c8.h"
#include "town/scene/response_checks.h"
#include "town/scene.h"
#include "town/player.h"
#include "town/scene/flags.h"

/* Looks up a response, applies the helper-result >= 5 override, then checks for a state fallback. */
void *select_lookup_with_progress_threshold(struct SceneObjectSet *set, s32 check_value, s32 selector) {
    void *result;

    if (check_table_result_below_minus_47() != 0) {
        return &scene_result_fallback;
    }
    result = update_entry_flags_and_get_response(&fur_shop_progress_threshold_response_entries, fur_shop_override_required_flags, set, selector);
    if (get_deepest_floor() >= 5) {
        func_80019880();
        result = &fur_shop_progress_threshold_response;
    }
    if (resolve_entry_flag(&fur_shop_progress_threshold_response_entries, set, selector) != 0) {
        result = select_response_by_deepest_floor(set, check_value, selector);
    }
    return result;
}
