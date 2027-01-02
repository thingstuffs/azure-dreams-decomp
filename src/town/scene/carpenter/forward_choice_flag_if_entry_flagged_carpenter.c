#include "common.h"
#include "town/scene/hooks.h"
#include "town/scene.h"

/* Calls apply_choice_flag_if_entry_flagged with object, entry_index and returns its result. */
s32 forward_choice_flag_if_entry_flagged_carpenter(SceneObjectSet *set, s32 entry_index) {
    return apply_choice_flag_if_entry_flagged(set, entry_index);
}
