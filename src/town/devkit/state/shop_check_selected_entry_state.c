#include "common.h"
#include "town/shop/state.h"


/* Return 2 when the selected flag is set and flag 0x1F9 is clear. */
#include "town/devkit/state.h"
#include "town/devkit/shop_selection_data.h"

s32 get_selected_flag_state(s32 unused_selection) {
    s32 result;

    result = 0;
    if (test_indexed_flag(devkit_shop_advance_guard_flag[0]) != 0) {
        result = (test_indexed_flag(0x1F9U) == 0) * 2;
    }
    return result;
}
