#include "town/scene/script_hooks.h"
#include "common.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"
#include "town/scene.h"
#include "town/data.h"
#include "town/scene/object/active_sets.h"

typedef s32 (*TownEntryAction)(TownObjectSet *, s32, s32);


/* Save the scene context and invoke the action for the selected choice. The action's result is returned to the
 * script that called this native, which stores it and can jump to it. */
s32 save_context_and_dispatch_entry_type(s32 unused_0, s32 unused_1, s32 unused_2, s32 unused_3) {
    TownObjectSet *set = active_object_sets + town_scene_root->unk_14;
    s32 choice_index = (u8)set->flags;
    s32 action_index;

    scene_current_entry_value = (s32)(unsigned long)town_scene_root->unk_00;
    action_index = (u8)set->flags;
    return ((TownEntryAction)set->choices[action_index].text)(
        set, choice_index, (s32)(unsigned long)town_scene_root->unk_00);
}
