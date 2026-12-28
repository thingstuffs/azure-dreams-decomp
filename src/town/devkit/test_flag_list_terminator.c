#include "town/devkit/shop_selection_data.h"
#include "common.h"
#include "town/shop/state.h"
#include "town/devkit.h"
#include "town/data.h"

/* Walk the row's flag list past the set flags; returns 1 when the end of the list is reached. */
s32 test_flag_list_terminator(s32 list_index) {
    s16 *entry;

    entry = row_requirement_flag_lists[row_flag_and_list_links[list_index].flag_list_index];
    while (test_indexed_flag(*entry) != 0) {
        entry += 1;
    }
    return *entry == 0;
}
