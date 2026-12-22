/* The same code as func_80878110, linked at another address. */
#include "town/scene/flag_list.h"
#include "town/scene/entry_conditions.h"
#include "common.h"
#include "town/shop/state.h"
#include "town/scene.h"


/* Skips entries accepted by test_linked_flag_80000c6c and checks whether the next entry is zero. */
s32 is_next_entry_zero_after_skipping(s32 list_index) {
    s16 *entry;

    entry = scene_flag_list_pointers[scene_flag_list_links[list_index].next];
    while (test_linked_flag_80000c6c(*entry) != 0) {
        entry += 1;
    }
    return *entry == 0;
}
