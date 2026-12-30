#include "common.h"
#include "town/scene.h"

struct SceneObjectSet;

/* If the set's entry flag is set, sets the chosen row's script flag, clears the entry flag and returns 1; else
 * returns 0. */
s32 forward_choice_flag_if_entry_flagged_pop_house(SceneObjectSet *set, s32 entry_index) {
    return apply_choice_flag_if_entry_flagged(set, entry_index);
}
