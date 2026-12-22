/* The same code as dispatch_first_rejected_entry, linked at another address. */
#include "town/scene/entry_conditions.h"
#include "town/scene/flag_list.h"
#include "town/scene.h"
#include "town/devkit/flag_test_imports.h"
#include "town/shop/state.h"


/* Scan the table for the first entry the query rejects and dispatch that index's callback. */
s32 dispatch_first_rejected_entry_b(void) {
    s32 index = 0;

    while (test_linked_flag_80000c6c(scene_flag_list_links[index].first) != 0) {
        index++;
    }
    return devkit_rejection_callbacks_b[devkit_rejection_callback_indices_b[index]](index);
}
