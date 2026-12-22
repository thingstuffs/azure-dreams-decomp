#include "script_symbols.h"
#include "modules/town_ovl_3ef1c8.h"
#include "town/scene/response_checks.h"
#include "town/scene/flags.h"
#include "town/player/state.h"
#include "town/scene.h"

/* Chooses response data using the selector, checked status, and progress flags, with an alternate handler. */
s32 *select_response_by_selector_and_flags(TownObjectSet *context, s32 check_value, s32 selector) {
    s32 *response;

    if (selector == 9) {
        if (check_table_result_below_minus_47() != 0) {
            if (get_script_flag_mask(F_sbs22_pad28) != 0) {
                return &fur_shop_below_threshold_response;
            }
            if (get_script_flag_mask(F_sbs04_pad07) == 0) {
                return &scene_result_fallback;
            }
        }
        response = apply_entry_position(fur_shop_selector_nine_response_entries, &scene_response_context, context, selector);
        if (resolve_entry_flag(fur_shop_selector_nine_response_entries, context, selector) != 0) {
            response = &fur_shop_flagged_selector_response;
        }
    } else if (selector == 1) {
        response = &fur_shop_selector_one_response;
    } else {
        invoke_alternate_handler_with_code_7_a_1();
        response = &fur_shop_other_selector_response;
    }
    return response;
}
