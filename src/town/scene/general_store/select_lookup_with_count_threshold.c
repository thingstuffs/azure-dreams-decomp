#include "modules/town_ovl_3ef1c8.h"
#include "town/scene/response_checks.h"
#include "town/scene.h"
#include "town/player.h"
#include "town/scene/flags.h"

/* Returns a fallback when the scene anchor's Z is below -47; else the Fur shop reply, overridden from floor 10 and by
 * the entry's clear flag. */
void *select_fur_shop_response_by_floor_ten(struct SceneObjectSet *set, s32 check_value, s32 selector) {
    void *response;

    if (check_table_result_below_minus_47() != 0) {
        return &scene_result_fallback;
    }
    response = update_entry_flags_and_get_response(&fur_shop_depth_ten_response_entries, fur_shop_override_required_flags, set, selector);
    if (get_deepest_floor() >= 10) {
        func_80019880();
        response = &fur_shop_depth_ten_response;
    }
    if (resolve_entry_flag(&fur_shop_depth_ten_response_entries, set, selector) != 0) {
        response = select_response_by_deepest_floor(set, check_value, selector);
    }
    return response;
}
