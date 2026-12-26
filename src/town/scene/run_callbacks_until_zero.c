#include "common.h"
#include "town/scene.h"
#include "town/system.h"
#include "town/scene/object.h"

/* Notify the object, then run its callbacks in order until one returns zero; return that index. */
s32 run_callbacks_until_zero(SceneObjectSet *set) {
    s32 choice_index = 0;

    /* These images store pairs of flag IDs at +0x14. */
    clear_listed_flag_pairs((FlagTestTargetPair16 *)set->flag_dependencies, set->flag_dependency_count);
    while (set->choices.rows[choice_index].predicate(set, choice_index) != 0) {
        choice_index++;
    }
    return choice_index;
}
