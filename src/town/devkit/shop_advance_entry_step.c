#include "town/devkit/shop_selection_data.h"
#include "common.h"
#include "town/shop/state.h"
#include "town/devkit.h"
#include "town/devkit/state.h"
#include "town/data.h"



/* If the guard is clear, 0x1F9 is set and the list is complete, mark the row, clear 0x1F9 and advance. Otherwise
 * check entry zero for the step flag and stay on this row. */
s32 advance_selected_flag_row(s32 index) {
    if (test_indexed_flag(row_advance_guard_flag_id[0]) == 0 &&
        test_indexed_flag(DEVKIT_SHOP_STEP) != 0) {
        if (test_flag_list_terminator(index) != 0) {
            set_indexed_flag(row_flag_and_list_links[index].flag_id);
            clear_indexed_flag(DEVKIT_SHOP_STEP);
            return advance_clear_flag_row();
        }
        set_entry_bit_flag(index, 0);
        return index;
    }
    set_entry_bit_flag(index, 0);
    return index;
}
