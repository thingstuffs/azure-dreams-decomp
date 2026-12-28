#include "shared/town_person_ids.h"
#include "script_symbols.h"
#include "modules/town_ovl_3ef1c8.h"
#include "town/scene/response_checks.h"
#include "town/scene/flags.h"
#include "town/player/state.h"
#include "town/scene.h"

/* Chooses response data using the selector, checked status, and progress flags, with an alternate handler. */
s32 *select_response_by_selector_and_flags(SceneObjectSet *set, s32 check_value, s32 person_id) {
    s32 *response;

    if (person_id == TOWN_PERSON_FUR) {
        if (check_table_result_below_minus_47() != 0) {
            if (get_script_flag_mask(F_sbs22_pad28) != 0) {
                return &fur_shop_below_threshold_response;
            }
            if (get_script_flag_mask(F_sbs04_pad07) == 0) {
                return &scene_result_fallback;
            }
        }
        response = update_entry_flags_and_get_response(fur_shop_selector_nine_response_entries, fur_shop_response_required_flags, set, person_id);
        if (resolve_entry_flag(fur_shop_selector_nine_response_entries, set, person_id) != 0) {
            response = &fur_shop_flagged_selector_response;
        }
    } else if (person_id == TOWN_PERSON_PLAYER) {
        response = &fur_shop_selector_one_response;
    } else {
        clear_sbs22_pad37_flag();
        response = &fur_shop_other_selector_response;
    }
    return response;
}
