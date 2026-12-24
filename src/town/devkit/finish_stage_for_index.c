#include "town/devkit/stage_dispatch.h"
#include "common.h"
#include "town/devkit.h"
#include "town/data.h"
#include "town/scene/flag_list.h"

/* Finish the row at index when step flag 0x278 is set and the row's flag list is set to its end. Flag 0x281 starts the rows 2 to 4
 * again; flag 0x288 marks the row done. Then go on to the first row whose flag is clear. Otherwise look at the row's entry 0 and
 * return the index. */
s32 finish_stage_for_index(s32 index) {
    if (test_indexed_flag(devkit_stage_flag_pairs[0].target) == 0 &&
        test_indexed_flag(0x278) != 0 &&
        test_flag_list_terminator(index) != 0) {
        if (test_indexed_flag(0x281) != 0) {
            clear_indexed_flag(devkit_rejection_flag_ids[2].first);
            clear_indexed_flag(devkit_rejection_flag_ids[3].first);
            clear_indexed_flag(devkit_rejection_flag_ids[4].first);
            clear_indexed_flag(0x281);
            clear_indexed_flag(0x280);
            clear_indexed_flag(0x278);
            return dispatch_first_rejected_entry();
        }

        if (test_indexed_flag(0x288) != 0) {
            set_indexed_flag(devkit_rejection_flag_ids[index].first);
            clear_indexed_flag(0x278);
            return dispatch_first_rejected_entry();
        }
    }

    set_flag_278_if_entry_bit_0(index, 0);
    return index;
}
