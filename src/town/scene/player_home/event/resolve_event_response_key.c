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

typedef s32 (*Callback)(s32, void *);


/* Return a speaker's response, from the first-time table on the first call and the repeat table later; the player's
 * entry 4 has its own replies. */
void *select_home_response_first_or_repeat(struct SceneObjectSet *object_set, s32 entry_index, s32 person_id)
{
    s32 index;
    TownEventState *state0;
    void **table;
    s16 *entry;

    state0 = town_event_state;
    if (state0->response_latch == 0) {
        state0->response_latch = 1;
        table = home_first_event_response_pointers;
    } else {
        table = home_repeat_event_response_pointers;
    }

    if (person_id == TOWN_PERSON_PLAYER) {
        TownEventState *state1;

        state1 = town_event_state;
        if (state1->selected_entry == 4) {
            if (town_scene_root->services->get_player_homerank(0) == 2) {
                if (count_enabled_town_entries() >= 3) {
                    return home_entry_4_three_enabled_response;
                }
            }
            return home_entry_4_default_event_response;
        }
        return table[state1->selected_entry];
    }

    for (index = 0; town_response_key_indices[index] != 0; index += 2) {
        entry = &town_response_key_indices[index];
        if (*entry == person_id)
            return table[entry[1]];
    }
    return home_default_event_response;
}
