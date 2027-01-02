#include "shared/town_person_ids.h"
#include "town/data.h"
#include "script_symbols.h"
#include "common.h"
#include "town/scene/mode_data.h"
#include "town/player/state.h"
#include "town/scene.h"

#include "shared/object_node.h"
#include "town/scene/restaurant_mode_responses.h"

/* Returns a restaurant response for Patty, Ghosh or the player, else NULL; talking to Patty sets Ft_paty_new. */
u8 *select_mode_response_marking_patty_new(s32 unused_0, s32 unused_1, s32 person_id) {
    u8 *result = NULL;

    if (person_id == TOWN_PERSON_PATTY) {
        set_script_flag_bit(Ft_paty_new);
        result = select_fallback_when_below_threshold(
            restaurant_patty_new_mode_response_pointers[scene_dispatch_mode_index]);
    } else if (person_id == TOWN_PERSON_GHOSH) {
        result = restaurant_kind_six_response;
    } else if (person_id == TOWN_PERSON_PLAYER) {
        if (scene_dispatch_mode_index != 3) {
            result = scene_selector_one_default_data;
        } else {
            result = scene_selector_one_mode_three_data;
        }
    }

    return result;
}
