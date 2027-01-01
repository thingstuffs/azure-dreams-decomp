#include "modules/town_ovl_3ef1c8.h"
#include "town/scene/response_checks.h"
#include "town/scene.h"
#include "town/scene/flags.h"

/* Return the fallback when the anchor is above z = -47. Otherwise set the current entry flag.
 * Keep the speaker's table reply unless the repeat flag calls for the meeting and floor checks. */
u8 *select_interaction_result_with_refresh(struct SceneObjectSet *set, s32 entry_index, s32 person_id) {
    u8 *result;

    if (is_scene_anchor_z_less_than_minus_47() != 0) {
        return scene_result_fallback;
    }
    result = update_entry_flags_and_get_response(fur_shop_entry_flag_interaction_response_entries,
                                                 fur_shop_override_required_flags, set, person_id);
    set_current_entry_script_flag();
    if (resolve_entry_flag(fur_shop_entry_flag_interaction_response_entries, set, person_id) != 0) {
        result = select_response_by_deepest_floor(set, entry_index, person_id);
    }
    return result;
}
