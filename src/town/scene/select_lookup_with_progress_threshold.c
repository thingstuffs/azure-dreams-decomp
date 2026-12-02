#include "modules/town_ovl_3ef1c8.h"
#include "town/scene/response_checks.h"
#include "town/scene.h"
#include "town/player.h"
#include "town/scene/flags.h"

/* Looks up a response, applies the helper-result >= 5 override, then checks for a state fallback. */
void *select_lookup_with_progress_threshold(s32 selector, s32 check_value, s32 lookup_value) {
    void *result;

    if (check_table_result_below_minus_47() != 0) {
        return &scene_result_fallback;
    }
    result = apply_entry_position(&fur_shop_progress_threshold_response_entries, &scene_override_context, selector, lookup_value);
    if (get_town_state_count() >= 5) {
        func_80019880();
        result = &fur_shop_progress_threshold_response;
    }
    if (resolve_entry_flag(&fur_shop_progress_threshold_response_entries, selector, lookup_value) != 0) {
        result = select_response_by_town_state_count(selector, check_value, lookup_value);
    }
    return result;
}
