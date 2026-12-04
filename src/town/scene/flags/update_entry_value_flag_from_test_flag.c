#include "common.h"
#include "town/scene/flags.h"


extern s32 test_indexed_flag_treating_indices(s32 flag);
extern void func_80003BCC(s32 flag);
extern void func_80003C1C(s32 flag);

/*
 * Sets or clears the entry's value flag according to its test flag, then sets the test flag.
 */
void update_entry_value_flag_from_test_flag(s32 entry_index) {
    if (test_indexed_flag_treating_indices(D_00003F58[entry_index].test_flag) != 0) {
        func_80003BCC(D_00003F58[entry_index].value);
    } else {
        func_80003C1C(D_00003F58[entry_index].value);
    }
    func_80003BCC(D_00003F58[entry_index].test_flag);
}
