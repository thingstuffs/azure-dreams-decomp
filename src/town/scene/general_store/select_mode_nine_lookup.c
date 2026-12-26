#include "shared/town_person_ids.h"
#include "modules/town_ovl_3ef1c8.h"
#include "town/scene/response_checks.h"
#include "town/scene.h"
#include "town/scene/flags.h"

/* Checks the input, then selects the mode-9 response with a state fallback or a fixed response. */
void *select_mode_nine_lookup(struct SceneObjectSet *set, s32 check_value, s32 person_id) {
    void *result;

    if (check_table_result_below_minus_47() != 0) {
        return &scene_result_fallback;
    }
    if (person_id == TOWN_PERSON_FUR) {
        set_fur_love_flag();
        result = apply_entry_position(&fur_shop_fur_love_response_entries, scene_response_context, set, TOWN_PERSON_FUR);
        if (resolve_entry_flag(&fur_shop_fur_love_response_entries, set, TOWN_PERSON_FUR) != 0) {
            result = select_response_by_deepest_floor(set, check_value, 9);
        }
    } else {
        result = &fur_shop_non_love_mode_response;
    }
    return result;
}
