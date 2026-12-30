#include "common.h"
#include "town/scene.h"

s32 forward_choice_flag_if_entry_flagged(SceneObjectSet *set, s32 entry_index) {
    return apply_choice_flag_if_entry_flagged(set, entry_index);
}
