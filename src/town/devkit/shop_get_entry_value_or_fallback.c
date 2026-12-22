#include "common.h"
#include "town/devkit.h"
#include "town/devkit/state.h"
#include "town/devkit/shop_selection_data.h"
#include "town/data.h"

/* Returns the current entry value or fallback address after calling set_entry_bit_flag. */
s32 read_flag_row_fallback(void) {
    s32 selected_value;
    if (devkit_shop_selection == 0) {
        selected_value = devkit_shop_rows[devkit_selected_shop_row].entries[1].value;
    } else {
        selected_value = (s32)devkit_shop_row_fallback_data;
    }
    set_entry_bit_flag(devkit_selected_shop_row, 1);
    return selected_value;
}
