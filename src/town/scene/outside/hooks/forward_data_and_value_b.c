#include "town/scene/record_actions.h"
#include "town/scene/hooks.h"
#include "town/scene.h"

s32 forward_unblocked_choice_i(SceneObjectSet *set, s32 entry_index) {
    return apply_choice_flag_if_unblocked(set, entry_index);
}
