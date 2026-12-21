#include "town/shop/state.h"
#include "common.h"
#include "town/scene/flags.h"

/*
 * Sets or clears the entry's value flag according to its test flag, then sets the test flag.
 */
void update_entry_value_flag_from_test_flag(s32 entry_index) {
    if (test_indexed_flag_treating_indices(scene_entry_test_value_flag_pairs[entry_index].test_flag) != 0) {
        func_80003BCC(scene_entry_test_value_flag_pairs[entry_index].value);
    } else {
        func_80003C1C(scene_entry_test_value_flag_pairs[entry_index].value);
    }
    func_80003BCC(scene_entry_test_value_flag_pairs[entry_index].test_flag);
}
