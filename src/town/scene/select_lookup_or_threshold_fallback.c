#include "modules/town_ovl_3ef1c8.h"
#include "town/scene/response_checks.h"
#include "town/scene.h"
#include "town/scene/flags.h"

/*
 * Returns fur_shop_below_threshold_response on the negative-threshold check; otherwise queries fur_shop_threshold_fallback_response_entries with
 * scene_response_context and substitutes fur_shop_flagged_entry_response when the follow-up check succeeds.
 */
s32 select_lookup_or_threshold_fallback(TownObjectSet *value, s32 check_value, s32 lookup_value) {
    s32 result;

    if (check_table_result_below_minus_47() != 0) {
        return (s32)&fur_shop_below_threshold_response;
    }
    result = apply_entry_position(&fur_shop_threshold_fallback_response_entries, &scene_response_context, value, lookup_value);
    if (resolve_entry_flag(&fur_shop_threshold_fallback_response_entries, value, lookup_value) != 0) {
        result = (s32)&fur_shop_flagged_entry_response;
    }
    return result;
}
