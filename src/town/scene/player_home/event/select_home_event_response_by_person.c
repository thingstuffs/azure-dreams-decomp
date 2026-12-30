#include "shared/town_person_ids.h"
#include "script_symbols.h"
#include "shared/town_event_state.h"
#include "common.h"
#include "shared/record_ptrs.h"


#include "town/scene/event/home_responses.h"
#include "town/scene.h"
#include "town/scene/player_home/init_home_bath_scene.h"
#include "town/player/state.h"
#include "town/scene/event.h"

#include "modules/town_ovl_3fe0d0_p00.h"
#include "town/data.h"
#include "shared/town_root.h"
#include "town/shop/home_rank.h"


/* Picks the reply for a speaker: person 0 gives the selected entry's or a default one, the player advances the event
 * dispatch, Weedy and Wreath have fixed ones. */
u8 *select_home_event_response_by_person(struct SceneObjectSet *set, s32 entry_index, s32 person_id) {
    u8 new_code;
    s32 entry_listed;
    s32 home_rank;
    TownEventState *event;
    TownEventState *same_event;

    if (person_id == 0) {
        clear_script_flag_bit(F_sbs01_pad13);
        event = town_event_state;
        entry_listed = check_event_value_in_list(event->selected_entry);
        if (entry_listed == 0) {
            home_rank = town_scene_root->services->get_player_homerank(0);
            if (home_rank != HOME_RANK_FULLY_EXPANDED) {
                return home_default_event_response;
            }
            new_code = find_first_enabled_entry_id();
            town_event_state->selected_entry = new_code;
        }
        same_event = town_event_state;
        if (same_event->selected_entry != 0) {
            return clear_home_ending_and_get_event_response(same_event->selected_entry);
        }
        return home_default_event_response;
    }
    if (person_id == TOWN_PERSON_PLAYER) {
        advance_event_dispatch_state();
        return select_home_response_first_or_repeat(set, entry_index, TOWN_PERSON_PLAYER);
    }
    if (person_id == TOWN_PERSON_WEEDY) {
        return scene_mode_event_data;
    }
    if (person_id == TOWN_PERSON_WREATH) {
        return scene_default_script;
    }
    return select_home_response_first_or_repeat(set, entry_index, person_id);
}
