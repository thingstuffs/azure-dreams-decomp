#include "shared/town_person_ids.h"
#include "modules/town_ovl_3ef1c8.h"
#include "town/scene/response_checks.h"
#include "town/scene.h"
#include "town/scene/flags.h"

/* Returns a fallback when the scene anchor's Z is less than -47; else Fur gets the love reply or a floor-based one,
 * others a fixed reply. */
u8 *select_fur_love_response_for_fur(struct SceneObjectSet *set, s32 entry_index, s32 person_id) {
    void *result;

    if (is_scene_anchor_z_less_than_minus_47() != 0) {
        return scene_result_fallback;
    }
    if (person_id == TOWN_PERSON_FUR) {
        set_script_flag_fur_love();
        result = update_entry_flags_and_get_response(fur_shop_fur_love_response_entries,
                                                     fur_shop_response_required_flags, set, TOWN_PERSON_FUR);
        if (resolve_entry_flag(fur_shop_fur_love_response_entries, set, TOWN_PERSON_FUR) != 0) {
            result = select_response_by_deepest_floor(set, entry_index, TOWN_PERSON_FUR);
        }
    } else {
        result = fur_shop_other_person_response;
    }
    return result;
}
