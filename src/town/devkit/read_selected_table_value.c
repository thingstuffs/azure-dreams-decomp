#include "common.h"
#include "town/devkit.h"
#include "town/data.h"

/* Settle the flags of pair 1, report the step and return the value of entry 0 in the selected row. The step flag belongs to the
 * editor: the call sets 0x278 in this one and 0x107 in the other. */
s32 read_selected_table_value(void) {
    s32 entry_value;
    s32 entry_index;

    propagate_indexed_flag_pair(1);
    entry_index = devkit_cursor_state;
    entry_value = devkit_cursor_slot_table[entry_index][0].unk_04;
    set_flag_278_if_entry_bit_0(entry_index, 1);
    dev_report_kind_mode_sno(1);
    return entry_value;
}
