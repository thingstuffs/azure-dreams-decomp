#include "modules/town_ovl_3ef1c8.h"
#include "town/scene/response_checks.h"
#include "town/scene.h"
#include "town/scene/flags.h"

/*
 * Returns fur_shop_below_threshold_response on the negative-threshold check; otherwise queries fur_shop_threshold_fallback_response_entries with
 * scene_response_context and substitutes fur_shop_flagged_entry_response when the follow-up check succeeds.
 */
void *select_lookup_or_threshold_fallback(SceneObjectSet *set, s32 check_value, s32 lookup_value) {
    void *result;

    if (check_table_result_below_minus_47() != 0) {
        return &fur_shop_below_threshold_response;
    }
    result = apply_entry_position(&fur_shop_threshold_fallback_response_entries, scene_response_context, set, lookup_value);
    if (resolve_entry_flag(&fur_shop_threshold_fallback_response_entries, set, lookup_value) != 0) {
        result = &fur_shop_flagged_entry_response;
    }
    return result;
}
