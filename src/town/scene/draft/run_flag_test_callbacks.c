#include "common.h"
#include "town/scene.h"
#include "town/scene/flags.h"
#include "town/system.h"

#include "town/scene/flags/bitmap_test.h"
#include "town/data.h"

/* Run callbacks until one returns zero, then return its index. */
s32 run_flag_test_callbacks(SceneObjectSet *set) {
    s32 choice_index;

    if (((set->flags >> OBJECT_SET_BANK_SHIFT) & 1) || test_object_bitmap_bit(repeat_entry_flag_id) == 0) {
        clear_listed_flag_pairs((FlagTestTargetPair16 *)set->flag_dependencies, set->flag_dependency_count);
    }
    choice_index = 0;
    while (set->choices.rows[choice_index].predicate(set, choice_index) != 0) {
        choice_index++;
    }
    return choice_index;
}
