#include "shared/town_event_state.h"
#include "common.h"
#include "shared/record_ptrs.h"
#include "town/scene.h"
#include "shared/town_root.h"
#include "town/shop/home_rank.h"


/* In selection mode 2, gives the choice the home spawn list built for the selected entry and returns 0; else
 * returns 1. */
s32 store_state_2_entry_by_callback(SceneObjectSet *set, s32 entry_index) {
    if (town_event_state->selection_mode == HOME_EVENT_SELECTED) {
        if (town_scene_root->services->get_player_homerank(0) == HOME_RANK_FULLY_EXPANDED) {
            set->choices.rows[entry_index].spawn_entries =
                build_home_spawn_list_by_flags(town_event_state->selected_entry);
        } else {
            set->choices.rows[entry_index].spawn_entries =
                build_home_spawn_list_for_selection(town_event_state->selected_entry);
        }
        return 0;
    }
    return 1;
}
