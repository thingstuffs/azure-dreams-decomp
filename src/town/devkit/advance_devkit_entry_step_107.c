#include "common.h"
#include "town/devkit/runtime_callback_owner_data.h"
#include "town/scene.h"
#include "town/data.h"
#include "town/scene/entry_flag_queries.h"
#include "town/devkit.h"

/* Advance the row at index. When step flag 0x107 is set and the row's flag list is set to its end, set the row's flag, clear the
 * step flag and go on to the first row whose flag is clear. Otherwise look at the row's entry 0 and return the index. */
s32 advance_devkit_entry_step_107(s32 index) {
    if (test_indexed_flag(devkit_scene_flag_pairs[0].target) == 0 && test_indexed_flag(0x107) != 0 && test_flag_list_terminator(index) != 0) {
        set_indexed_flag(devkit_gated_step_flags[index].flag_id);
        clear_indexed_flag(0x107);
        return advance_clear_flag_row();
    }
    set_flag_107_if_entry_bit_0(index, 0);
    return index;
}
