#include "common.h"
#include "shared/town_event_state.h"
#include "town/scene.h"

/* In mode 8, position the first spawn by home rank and attach the list to this choice.
 * Return zero on a match and one otherwise. */
s32 store_choice_value_block_in_mode_eight(SceneObjectSet *set, s32 index) {
    if (town_event_state->selection_mode == HOME_EVENT_RETURN_FAILED_EMPTY) {
        set->choices.rows[index].spawn_entries = fill_home_single_slot_spawn_offsets();
        return 0;
    }
    return 1;
}
