#include "common.h"
#include "town/data.h"
#include "town/scene/flag_list.h"
#include "town/devkit.h"

/* Advance the row at index. When step flag 0x278 is set and the row's flag list is set to its end, set the row's flag, clear the
 * step flag and go on to the first row whose flag is clear. Otherwise look at the row's entry 0 and return the index. */
s32 advance_devkit_entry_step_278(s32 index) {
    if (test_indexed_flag(devkit_stage_flag_pairs[0].target) == 0 && test_indexed_flag(0x278) != 0 && test_flag_list_terminator(index) != 0) {
        set_indexed_flag(devkit_rejection_flag_ids[index].first);
        clear_indexed_flag(0x278);
        return dispatch_first_rejected_entry();
    }
    set_flag_278_if_entry_bit_0(index, 0);
    return index;
}
