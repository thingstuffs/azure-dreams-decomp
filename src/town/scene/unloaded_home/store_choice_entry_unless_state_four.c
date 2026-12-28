#include "common.h"
#include "town/scene/object.h"
#include "town/scene/state_data.h"
#include "town/scene/choice_data.h"
#include "town/scene.h"

/* Store the selected state block unless state four is already active. */
s32 store_choice_entry_unless_state_four(SceneObjectSet *set, s32 index) {
    if (scene_update_state != 4) {
        set->choices.rows[index].spawn_entries = func_80017F5C(scene_choice_index);
        return 1;
    }
    return 0;
}
