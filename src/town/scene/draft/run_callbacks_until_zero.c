#include "common.h"
#include "town/scene.h"
#include "town/system.h"
#include "town/scene/object.h"

/* Clear the set's listed flag pairs, then return the index of the first choice whose predicate returns 0. */
s32 run_callbacks_until_zero(FlagPairObjectSet *set) {
    s32 choice_index = 0;

    clear_listed_flag_pairs(set->flag_pairs, set->flag_pair_count);
    while (set->choices.rows[choice_index].predicate(set, choice_index) != 0) {
        choice_index++;
    }
    return choice_index;
}
