#include "shared/town_event_state.h"
#include "common.h"
#include "shared/record_ptrs.h"
#include "town/scene.h"
#include "shared/town_root.h"


/* Updates the selected entry using a callback-selected lookup when state is 2. */
s32 store_state_2_entry_by_callback(TownObjectSet *object, s32 entry_index) {
    if (town_event_state->selection_mode == 2) {
        if (town_scene_root->services->callback_2D4(0) == 2) {
            object->choices[entry_index].value =
                build_selected_entry_output(town_event_state->selected_entry);
        } else {
            object->choices[entry_index].value =
                build_entry_list(town_event_state->selected_entry);
        }
        return 0;
    }
    return 1;
}
