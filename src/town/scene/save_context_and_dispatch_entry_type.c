#include "town/scene/script_hooks.h"
#include "common.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"
#include "town/scene.h"
#include "town/data.h"
#include "town/scene/object/active_sets.h"

/* Save the scene context and invoke the action for the selected choice. The action's result is returned to the
 * script that called this native, which stores it and can jump to it. */
void *save_context_and_dispatch_entry_type(s32 unused_0, s32 unused_1, s32 unused_2, s32 unused_3) {
    SceneObjectSet *set = active_object_sets + town_scene_root->extra_id;
    s32 choice_index = (u8)set->flags;
    s32 action_index;

    scene_current_entry_value = town_scene_root->slot;
    action_index = (u8)set->flags;
    return set->choices.rows[action_index].text(set, choice_index, town_scene_root->slot);
}
