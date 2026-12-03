#include "common.h"
#include "m2c_compat.h"
#include "town/scene.h"
#include "town/scene/flags.h"
#include "town/system.h"

extern s32 test_object_bitmap_bit(s32 flagIndex);
#include "town/data.h"

/* Run callbacks until one returns zero, then return its index. */
s32 run_flag_test_callbacks(TownObjectSet *context) {
    s32 callback_index;

    if (((context->flags >> 0x17) & 1) ||
        (test_object_bitmap_bit(*(__typeof__(repeat_entry_flag_id) *)0x800160B2) == 0)) {
        clear_listed_flag_pairs((s16 *)context->flag_dependencies,
                      context->flag_dependency_count);
    }
    callback_index = 0;

    while (context->choices[callback_index].predicate(context, callback_index) != 0) {
        callback_index++;
    }
    return callback_index;
}
