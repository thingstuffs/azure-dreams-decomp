#include "modules/town_ovl_3ef1c8.h"
#include "town/scene.h"

/* Passes context and entry_index to apply_choice_flag_if_entry_flagged. */
s32 forward_choice_flag_if_entry_flagged_general_store(SceneObjectSet *set, s32 entry_index) {
    return apply_choice_flag_if_entry_flagged(set, entry_index);
}
