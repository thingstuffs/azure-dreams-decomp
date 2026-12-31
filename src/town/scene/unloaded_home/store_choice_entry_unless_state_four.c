#include "common.h"
#include "town/scene/object.h"
#include "town/scene/state_data.h"
#include "town/scene/choice_data.h"
#include "town/scene.h"

/* Outside state 4, use scene_choice_index to set the second spawn's callback and offsets, attach the list to the
 * choice and return 1. In state 4 return 0. */
s32 store_choice_entry_unless_state_four(SceneObjectSet *set, s32 index) {
    if (scene_update_state != HOME_UPDATE_CHECK_RETURN) {
        set->choices.rows[index].spawn_entries = set_spawn_callback_and_offsets_by_index_b(scene_choice_index);
        return 1;
    }
    return 0;
}
