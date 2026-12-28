/* State lookup with entry predicate overrides */
#include "town/scene.h"

/* Private declarations retained from the member sources. */
/* State lookup with entry predicate overrides */

#include "modules/town_ovl_3ef1c8.h"
#include "script_symbols.h"
#include "town/scene/response_checks.h"
#include "town.h"
#include "town/player/state.h"
#include "town/player.h"

s32 check_any_entry_matches_predicate(void) {
    u8 *entry = &fur_shop_predicate_pair_ids;

    if (fur_shop_predicate_pair_ids != 0) {
        do {
            if (is_building_in_slot_first_byte(*entry) != 0) {
                return 1;
            }
            entry++;
        } while (*entry != 0);
    }
    return 0;
}

/* Runs three flag handlers once the required flag is set and the shared completion flag is clear. */
s32 consume_required_flag_once(s32 requiredFlag, s32 completionFlag) {
    if (get_script_flag_mask(requiredFlag) == 0) {
        return 1;
    }
    if (get_script_flag_mask(F_sbs22_pad39) != 0) {
        return 1;
    }
    set_script_flag_bit(F_sbs22_pad39);
    set_script_flag_bit(completionFlag);
    clear_script_flag_bit(requiredFlag);
    return 0;
}

/* Selects the response by the deepest floor reached, with limits at 5, 10, 15 and 25; script flags skip a response or
 * allow it once more. A shop override comes first. */
s32 *select_response_by_deepest_floor(struct SceneObjectSet *set, s32 check_value, s32 unused_selector) {
    s32 *result;
    s32 value;

    if (check_veldil_meeting_once(set, check_value) != 0) {
        result = &fur_shop_override_flag_response;
    } else {
        value = get_deepest_floor();
        if ((get_script_flag_mask(F_sbs22_pad30) == 0) && ((value < 5) || (consume_required_flag_once(0x47E, 0x79A) != 0))) {
            result = &fur_shop_first_depth_response;
            set_script_flag_bit(F_sbs04_pad08);
        } else if ((get_script_flag_mask(F_sbs22_pad31) == 0) && ((value < 0xA) || (consume_required_flag_once(0x47E, 0x79B) != 0))) {
            result = &fur_shop_second_depth_response;
            set_script_flag_bit(F_sbs04_pad08);
        } else if ((get_script_flag_mask(F_sbs22_pad32) == 0) && ((value < 0xF) || (consume_required_flag_once(0x47E, 0x79C) != 0))) {
            result = &fur_shop_third_depth_response;
            set_script_flag_bit(F_sbs04_pad08);
        } else if ((get_script_flag_mask(F_sbs22_pad33) == 0) && (((value < 0x19) && (check_any_entry_matches_predicate() != 0))
            || (consume_required_flag_once(0x47E, 0x79D) != 0))) {
            result = &fur_shop_fourth_depth_response;
            set_script_flag_bit(F_sbs04_pad08);
        } else {
            result = &fur_shop_depth_fallback_response;
        }
        set_script_flag_bit(F_sbs22_pad39);
    }
    return result;
}
