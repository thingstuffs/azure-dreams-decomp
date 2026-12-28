#include "town/scene/record_actions.h"
#include "town/scene/hooks.h"
#include "town/scene.h"

s32 forward_data_and_value_b(SceneObjectSet *set, s32 entry_index) {
    return apply_choice_flag_if_unblocked(set, entry_index);
}
