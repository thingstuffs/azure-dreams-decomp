#include "common.h"
#include "town/devkit.h"
#include "town/data.h"

/* Settle the flags of pair 1, maybe set a step flag for the selected row, report the shop state and return the value
 * of the row's entry 0. */
s32 propagate_flag_pair_and_get_cursor_entry_value(void) {
    s32 entry_value;
    s32 entry_index;

    propagate_indexed_flag_pair(1);
    entry_index = devkit_cursor_state;
    entry_value = row_column_step_entries[entry_index][0].unk_04;
    set_flag_278_if_entry_bit_0(entry_index, 1);
    dev_report_kind_mode_sno(1);
    return entry_value;
}
