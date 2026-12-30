#include "shared/town_person_ids.h"
#include "town/scene/event/home_responses.h"
#include "town/scene/event_lookup_data.h"
#include "shared/town_event_state.h"
#include "common.h"
#include "town/scene.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"
#include "town/scene/event.h"
#include "town/data.h"
#include "town/shop/home_rank.h"

typedef s32 (*Callback)(s32, void *);


/* Return a speaker's response, from the first-time table on the first call and the repeat table later; the player's
 * entry 4 has its own replies. */
u8 *select_home_response_first_or_repeat(struct SceneObjectSet *object_set, s32 entry_index, s32 person_id)
{
    s32 index;
    TownEventState *event_state;
    u8 **response_table;
    s16 *entry;

    event_state = town_event_state;
    if (event_state->response_latch == 0) {
        event_state->response_latch = 1;
        response_table = home_first_event_response_pointers;
    } else {
        response_table = home_repeat_event_response_pointers;
    }

    if (person_id == TOWN_PERSON_PLAYER) {
        TownEventState *same_event_state;

        same_event_state = town_event_state;
        if (same_event_state->selected_entry == 4) {
            if (town_scene_root->services->get_player_homerank(0) == HOME_RANK_FULLY_EXPANDED) {
                if (count_enabled_town_entries() >= 3) {
                    return home_entry_4_three_enabled_response;
                }
            }
            return home_entry_4_default_event_response;
        }
        return response_table[same_event_state->selected_entry];
    }

    for (index = 0; town_response_key_indices[index] != 0; index += 2) {
        entry = &town_response_key_indices[index];
        if (*entry == person_id)
            return response_table[entry[1]];
    }
    return home_default_event_response;
}
