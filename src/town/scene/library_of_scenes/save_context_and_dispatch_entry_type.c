#include "town/scene/script_hooks.h"
#include "common.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"
#include "town/scene.h"
#include "town/data.h"
#include "town/scene/object/active_sets.h"

/* Save the scene context and invoke the action for the selected choice. The action's result is returned to the
 * script that called this native, which stores it and can jump to it. */
void *save_context_and_dispatch_entry_type(void) {
    SceneObjectSet *set = active_object_sets + town_scene_root->object_set_index;
    s32 choice_index = (u8)set->flags;
    s32 action_index;

    scene_current_entry_value = town_scene_root->slot;
    action_index = (u8)set->flags;
    return set->choices.rows[action_index].select_response(set, choice_index, town_scene_root->slot);
}
