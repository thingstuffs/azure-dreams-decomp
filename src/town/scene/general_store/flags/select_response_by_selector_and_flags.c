#include "shared/town_person_ids.h"
#include "script_symbols.h"
#include "modules/town_ovl_3ef1c8.h"
#include "town/scene/response_checks.h"
#include "town/scene/flags.h"
#include "town/player/state.h"
#include "town/scene.h"

/* Chooses Fur's shop response by the player's height and script flags, including the repeat flag. The player gets a
 * fixed reply and other speakers clear F_sbs22_pad37 and get a different reply. */
u8 *select_response_by_selector_and_flags(SceneObjectSet *set, s32 entry_index, s32 person_id) {
    u8 *response;

    if (person_id == TOWN_PERSON_FUR) {
        if (is_scene_anchor_z_less_than_minus_47() != 0) {
            if (get_script_flag_mask(F_sbs22_pad28) != 0) {
                return fur_shop_below_threshold_response;
            }
            if (get_script_flag_mask(F_sbs04_pad07) == 0) {
                return scene_result_fallback;
            }
        }
        response = update_entry_flags_and_get_response(fur_shop_selector_nine_response_entries,
                                                       fur_shop_response_required_flags, set, person_id);
        if (resolve_entry_flag(fur_shop_selector_nine_response_entries, set, person_id) != 0) {
            response = fur_shop_flagged_selector_response;
        }
    } else if (person_id == TOWN_PERSON_PLAYER) {
        response = fur_shop_selector_one_response;
    } else {
        clear_script_flag_sbs22_pad37();
        response = fur_shop_other_selector_response;
    }
    return response;
}
