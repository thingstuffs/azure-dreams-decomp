#include "common.h"
#include "town/scene/entry_requests.h"
#include "town.h"
#include "town/scene.h"

/* If the set's entry flag is set, transfer it to the indexed choice's script flag and return 1. Otherwise return 0. */
s32 forward_choice_flag_if_entry_flagged_weapon_shop_c(SceneObjectSet *set, s32 entry_index) {
    return apply_choice_flag_if_entry_flagged(set, entry_index);
}
