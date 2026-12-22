#include "common.h"
#include "town/scene.h"
#include "town/scene/flags.h"
#include "town/system.h"

#include "town/scene/flags/bitmap_test.h"
#include "town/data.h"

/* Run callbacks until one returns zero, then return its index. */
s32 run_flag_test_callbacks(TownObjectSet *set) {
    s32 callback_index;

    if (((set->flags >> 0x17) & 1) ||
        (test_object_bitmap_bit(*(__typeof__(repeat_entry_flag_id) *)0x800160B2) == 0)) {
        clear_listed_flag_pairs((s16 *)set->flag_dependencies,
                      set->flag_dependency_count);
    }
    callback_index = 0;

    while (set->choices[callback_index].predicate(set, callback_index) != 0) {
        callback_index++;
    }
    return callback_index;
}
