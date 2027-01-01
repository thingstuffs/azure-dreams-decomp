#include "common.h"
#include "town/scene/hooks.h"
#include "town/scene.h"

/* Pass the context and entry index to apply_choice_flag_if_entry_flagged. */
s32 forward_choice_flag_if_entry_flagged_weapon_shop(SceneObjectSet *set, s32 entry_index) {
    return apply_choice_flag_if_entry_flagged(set, entry_index);
}
