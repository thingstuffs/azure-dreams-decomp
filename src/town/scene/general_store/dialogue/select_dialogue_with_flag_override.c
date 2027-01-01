#include "script_symbols.h"
#include "modules/town_ovl_3ef1c8.h"
#include "town/scene/response_checks.h"
#include "town/scene/dialogue.h"
#include "town/player/state.h"
#include "town/scene/flags.h"

/* Returns a fallback when the z of the scene anchor is below -47; else selects dialogue, which the entry's flag can override. */
u8 *select_dialogue_with_flag_override(struct SceneObjectSet *set, s32 entry_index, s32 person_id) {
    void *dialogue;

    if (is_scene_anchor_z_less_than_minus_47() != 0) {

        return scene_result_fallback;
    }
    dialogue = update_entry_flags_and_get_response(fur_shop_dialogue_override_entries, fur_shop_response_required_flags,
                                                   set, person_id);
    if (resolve_entry_flag(fur_shop_dialogue_override_entries, set, person_id) != 0) {
        if (get_script_flag_mask(F_sbs22_pad29) != 0) {

            dialogue = fur_shop_dialogue_flag_override_response;
        } else {
            dialogue = select_response_by_deepest_floor(set, entry_index, person_id);
        }
    }
    return dialogue;
}
