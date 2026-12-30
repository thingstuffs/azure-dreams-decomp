#include "shared/town_person_ids.h"
#include "town/data.h"
#include "common.h"
#include "town/scene/mode_data.h"
#include "town/scene.h"
#include "town/scene/restaurant_mode_responses.h"

/* Returns a restaurant response for Patty, Ghosh or the player, else NULL; Patty's and the player's depend on the
 * dispatch mode. */
u8 *select_mode_response_by_kind(s32 unused_0, s32 unused_1, s32 person_id) {
    u8 *response = NULL;

    if (person_id == TOWN_PERSON_PATTY) {
        response = select_fallback_when_below_threshold(restaurant_mode_response_pointers[scene_dispatch_mode_index]);
    } else if (person_id == TOWN_PERSON_GHOSH) {
        response = restaurant_kind_six_response;
    } else if (person_id == TOWN_PERSON_PLAYER) {
        if (scene_dispatch_mode_index != 3) {
            response = scene_selector_one_default_data;
        } else {
            response = scene_selector_one_mode_three_data;
        }
    }

    return response;
}
