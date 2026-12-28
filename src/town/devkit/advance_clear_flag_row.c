#include "common.h"
#include "town/shop/state.h"
#include "town/devkit.h"
#include "town/data.h"

/* Advance the first row whose flag is clear and return the result. */
s32 advance_clear_flag_row(void) {
    s32 index = 0;

    while (test_indexed_flag(row_flag_and_list_links[index].flag_id) != 0) {
        index += 1;
    }
    return advance_selected_flag_row(index);
}
