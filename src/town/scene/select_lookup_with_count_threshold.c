#include "modules/town_ovl_3ef1c8.h"
#include "town/scene/response_checks.h"
#include "town/scene.h"
#include "town/player.h"
#include "town/scene/flags.h"

/* Looks up a response, applies the helper-result >= 10 override, then checks for a state fallback. */
s32 select_lookup_with_count_threshold(s32 object, s32 check_value, s32 selection) {
    s32 response;

    if (check_table_result_below_minus_47() != 0) {
        return (s32)&scene_result_fallback;
    }
    response = apply_entry_position(&fur_shop_count_threshold_response_entries, &scene_override_context, object, selection);
    if (get_town_state_count() >= 10) {
        func_80019880();
        response = (s32)&fur_shop_count_threshold_response;
    }
    if (resolve_entry_flag(&fur_shop_count_threshold_response_entries, object, selection) != 0) {
        response = select_response_by_town_state_count(object, check_value, selection);
    }
    return response;
}
