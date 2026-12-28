#include "shared/town_person_ids.h"
#include "script_symbols.h"
#include "common.h"
#include "town/scene/mode_data.h"
#include "town/player/state.h"
#include "town/scene.h"

#include "shared/object_node.h"
#include "town/scene/restaurant_mode_responses.h"

/* Returns a restaurant response for the player, Patty or Guy, else 0; talking to Patty also sets Ft_paty_love. */
u8 *select_data_by_mode_and_index(struct SceneObjectSet *unused_set, s32 unused_index, s32 person_id) {
    u8 *result = 0;

    if (person_id == TOWN_PERSON_PATTY) {
        result = select_fallback_when_below_threshold(restaurant_patty_love_mode_response_pointers[scene_dispatch_mode_index]);
        set_script_flag_bit(Ft_paty_love);
    } else if (person_id == TOWN_PERSON_PLAYER) {
        if (scene_dispatch_mode_index != 3) {
            result = scene_selector_one_default_data;
        } else {
            result = scene_selector_one_mode_three_data;
        }
    } else if (person_id == TOWN_PERSON_GUY) {
        result = restaurant_selector_three_response;
    }

    return result;
}

