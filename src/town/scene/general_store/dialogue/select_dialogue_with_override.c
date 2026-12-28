#include "script_symbols.h"
#include "modules/town_ovl_3ef1c8.h"
#include "town/scene/response_checks.h"
#include "town/scene/dialogue.h"
#include "town/player/state.h"
#include "town/scene/flags.h"

/* Selects dialogue, then applies a script-flag response or state fallback when the table check passes. */
void *select_dialogue_with_flag_override(struct SceneObjectSet *set, s32 check_value, s32 selector) {
    void *dialogue;

    if (check_table_result_below_minus_47() != 0) {

        return &scene_result_fallback;
    }
    dialogue = update_entry_flags_and_get_response(&fur_shop_dialogue_override_entries, fur_shop_response_required_flags, set, selector);
    if (resolve_entry_flag(&fur_shop_dialogue_override_entries, set, selector) != 0) {
        if (get_script_flag_mask(F_sbs22_pad29) != 0) {

            dialogue = &fur_shop_dialogue_flag_override_response;
        } else {
            dialogue = select_response_by_deepest_floor(set, check_value, selector);
        }
    }
    return dialogue;
}
