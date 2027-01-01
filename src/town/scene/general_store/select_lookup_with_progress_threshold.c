#include "modules/town_ovl_3ef1c8.h"
#include "town/scene/response_checks.h"
#include "town/scene.h"
#include "town/player.h"
#include "town/scene/flags.h"

/* Returns a fallback if the z of the scene anchor is below -47; else a response, replaced from deepest floor 5 and by the
 * entry flag's override. */
u8 *select_lookup_with_progress_threshold(struct SceneObjectSet *set, s32 entry_index, s32 person_id) {
    void *result;

    if (is_scene_anchor_z_less_than_minus_47() != 0) {
        return scene_result_fallback;
    }
    result = update_entry_flags_and_get_response(fur_shop_progress_threshold_response_entries,
                                                 fur_shop_override_required_flags, set, person_id);
    if (get_deepest_floor() >= 5) {
        set_current_entry_script_flag();
        result = fur_shop_progress_threshold_response;
    }
    if (resolve_entry_flag(fur_shop_progress_threshold_response_entries, set, person_id) != 0) {
        result = select_response_by_deepest_floor(set, entry_index, person_id);
    }
    return result;
}
