#include "common.h"
#include "town/scene/object.h"
#include "town/scene/state_data.h"
#include "town/scene/choice_data.h"
#include "shared/town_event_state.h"

/* Unless scene_update_state is 3, give the choice a spawn list with the second spawn's callback and offsets selected
 * by scene_choice_index. Return 1 if updated, otherwise 0. */
s32 store_choice_entry_unless_state_three(SceneObjectSet *set, s32 entry_index) {
    if (scene_update_state != HOME_UPDATE_VELDIL_CHOICE) {
        set->choices.rows[entry_index].spawn_entries = set_spawn_callback_and_offsets_by_index(scene_choice_index);
        return 1;
    }
    return 0;
}
