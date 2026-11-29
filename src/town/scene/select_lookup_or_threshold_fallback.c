#include "modules/town_ovl_3ef1c8.h"
#include "town/scene/response_checks.h"
#include "town/scene.h"
#include "town/scene/flags.h"

/*
 * Returns fur_shop_below_threshold_response on the negative-threshold check; otherwise queries D_8001A984 with
 * scene_response_context and substitutes D_8001F560 when the follow-up check succeeds.
 */
s32 select_lookup_or_threshold_fallback(TownObjectSet *value, s32 check_value, s32 lookup_value) {
    s32 result;

    if (check_table_result_below_minus_47() != 0) {
        return (s32)&fur_shop_below_threshold_response;
    }
    result = apply_entry_position(&D_8001A984, &scene_response_context, value, lookup_value);
    if (resolve_entry_flag(&D_8001A984, value, lookup_value) != 0) {
        result = (s32)&D_8001F560;
    }
    return result;
}
