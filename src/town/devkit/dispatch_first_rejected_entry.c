#include "common.h"
#include "town/devkit.h"
#include "town/scene/entry_conditions.h"
#include "town/scene/flag_list.h"

/* Call the callback of the first row whose flag is clear and return its result. */
s32 dispatch_first_rejected_entry(void) {
    s32 index = 0;

    while (test_indexed_flag(devkit_rejection_flag_ids[index].first) != 0) {
        index++;
    }
    return devkit_rejection_callbacks[devkit_rejection_callback_indices[index]](index);
}
