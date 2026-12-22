#include "modules/town_ovl_3ef1c8.h"
#include "town/scene/response_checks.h"
#include "town/scene.h"
#include "town/scene/flags.h"

/* Checks the input, then selects the mode-9 response with a state fallback or a fixed response. */
void *select_mode_nine_lookup(struct TownObjectSet *set, s32 check_value, s32 selector) {
    void *result;

    if (check_table_result_below_minus_47() != 0) {
        return &scene_result_fallback;
    }
    if (selector == 9) {
        set_fur_love_flag();
        result = apply_entry_position(&fur_shop_fur_love_response_entries, &scene_response_context, set, 9);
        if (resolve_entry_flag(&fur_shop_fur_love_response_entries, set, 9) != 0) {
            result = select_response_by_town_state_count(set, check_value, 9);
        }
    } else {
        result = &fur_shop_non_love_mode_response;
    }
    return result;
}
