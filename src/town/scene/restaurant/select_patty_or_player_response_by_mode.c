#include "shared/town_person_ids.h"
#include "script_symbols.h"
#include "common.h"
#include "town/scene/mode_data.h"
#include "town/player/state.h"
#include "town/scene.h"
#include "town/scene/restaurant_mode_responses.h"

/* Return Patty's or the player's restaurant response for the dispatch mode (NULL for others); talking to Patty sets
 * Ft_paty_love. */
u8 *select_patty_or_player_response_by_mode(s32 unused_a, s32 unused_b, s32 person_id) {
    u8 *result = NULL;

    if (person_id == TOWN_PERSON_PATTY) {
        set_script_flag_bit(Ft_paty_love);
        result = select_fallback_when_below_threshold(
            restaurant_patty_love_selector_response_pointers[scene_dispatch_mode_index]);
    } else if (person_id == TOWN_PERSON_PLAYER) {
        if (scene_dispatch_mode_index != 3) {
            result = scene_selector_one_default_data;
        } else {
            result = scene_selector_one_mode_three_data;
        }
    }

    return result;
}
