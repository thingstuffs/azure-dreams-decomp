/* This function exists twice. The other copy gives the address of the selected flag as a literal. */
#include "town/shop/state.h"
#include "town/scene/entry_flag_queries.h"
#include "common.h"
#include "town/scene/flags.h"

/* Return 2 when the selected flag is set and flag 0x1F9 is clear. */
s32 get_selected_flag_stage(s32 unused_captured_value) {
    s32 result;

    result = 0;
    if (test_indexed_flag_treating_indices(scene_entry_first_value_flag_alias[0]) != 0) {
        result = (test_indexed_flag_treating_indices(0x1F9U) == 0) * 2;
    }
    return result;
}
