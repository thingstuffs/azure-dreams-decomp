#include "common.h"
#include "town/devkit.h"
#include "town/devkit/flag_test_imports.h"
#include "town/scene/entry_conditions.h"
#include "town/scene/flag_list.h"

/* Scan the table for the first entry the query rejects and dispatch that index's callback. */
s32 dispatch_first_rejected_entry(void) {
    s32 index = 0;

    while (test_indexed_flag_80700D74(devkit_rejection_flag_ids[index].first) != 0) {
        index++;
    }
    return devkit_rejection_callbacks[devkit_rejection_callback_indices[index]](index);
}
