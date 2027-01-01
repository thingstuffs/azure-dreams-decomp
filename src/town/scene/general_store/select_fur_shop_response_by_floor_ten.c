#include "modules/town_ovl_3ef1c8.h"
#include "town/scene/response_checks.h"
#include "town/scene.h"
#include "town/player.h"
#include "town/scene/flags.h"

/* Return the fallback when the anchor is above z = -47. Use the speaker's table reply until the player
 * has reached floor 10, then use the floor-10 reply. A set repeat flag overrides either choice. */
u8 *select_fur_shop_response_by_floor_ten(struct SceneObjectSet *set, s32 entry_index, s32 person_id) {
    void *response;

    if (is_scene_anchor_z_less_than_minus_47() != 0) {
        return scene_result_fallback;
    }
    response = update_entry_flags_and_get_response(fur_shop_depth_ten_response_entries,
                                                   fur_shop_override_required_flags, set, person_id);
    if (get_deepest_floor() >= 10) {
        set_current_entry_script_flag();
        response = fur_shop_depth_ten_response;
    }
    if (resolve_entry_flag(fur_shop_depth_ten_response_entries, set, person_id) != 0) {
        response = select_response_by_deepest_floor(set, entry_index, person_id);
    }
    return response;
}
