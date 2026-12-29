#include "shared/town_event_state.h"
#include "common.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"
#include "town/scene.h"
#include "town/scene/event.h"


/* In mode 2 attach a spawn list for the selected entry, using zero for an unlisted entry. Rank 2 also uses the
 * selection flags. */
s32 store_mode_2_selection_in_entry(SceneObjectSet *set, s32 entry_index) {
    u8 mode;

    mode = town_event_state->selection_mode;
    if (mode == HOME_EVENT_SELECTED) {
        if (town_scene_root->services->get_player_homerank(0) == mode) {
            if (check_event_value_in_list(town_event_state->selected_entry) != 0) {
                set->choices.rows[entry_index].spawn_entries =
                    build_home_spawn_list_by_flags(town_event_state->selected_entry);
                return 0;
            } else {
                set->choices.rows[entry_index].spawn_entries =
                    build_home_spawn_list_by_flags(0);
                return 0;
            }
        } else {
            s32 selection;

            if (check_event_value_in_list(town_event_state->selected_entry) != 0) {
                selection = town_event_state->selected_entry;
            } else {
                selection = 0;
            }
            set->choices.rows[entry_index].spawn_entries =
                build_home_spawn_list_for_selection(selection);
            return 0;
        }
    }
    return 1;
}
