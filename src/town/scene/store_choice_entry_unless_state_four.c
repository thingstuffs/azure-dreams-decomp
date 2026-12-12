#include "common.h"
#include "town/scene/object.h"
#include "town/scene/state_data.h"
#include "town/scene/choice_data.h"
#include "town/scene.h"

extern TownSceneCopiedState *func_80017F5C(s32);

/* Store the selected state block unless state four is already active. */
s32 store_choice_entry_unless_state_four(TownObjectSet *set, s32 index) {
    if (scene_update_state != 4) {
        set->choices[index].value = func_80017F5C(scene_choice_index);
        return 1;
    }
    return 0;
}
