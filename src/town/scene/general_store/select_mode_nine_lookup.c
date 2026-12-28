#include "shared/town_person_ids.h"
#include "modules/town_ovl_3ef1c8.h"
#include "town/scene/response_checks.h"
#include "town/scene.h"
#include "town/scene/flags.h"

/* Returns a fallback when the scene anchor's Z is below -47; else Fur gets the love reply or a floor-based one,
 * others a fixed reply. */
void *select_fur_love_response_for_fur(struct SceneObjectSet *set, s32 check_value, s32 person_id) {
    void *result;

    if (check_table_result_below_minus_47() != 0) {
        return &scene_result_fallback;
    }
    if (person_id == TOWN_PERSON_FUR) {
        set_fur_love_flag();
        result = update_entry_flags_and_get_response(&fur_shop_fur_love_response_entries, fur_shop_response_required_flags, set, TOWN_PERSON_FUR);
        if (resolve_entry_flag(&fur_shop_fur_love_response_entries, set, TOWN_PERSON_FUR) != 0) {
            result = select_response_by_deepest_floor(set, check_value, 9);
        }
    } else {
        result = &fur_shop_other_person_response;
    }
    return result;
}
