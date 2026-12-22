#include "common.h"
#include "town/devkit.h"
#include "town/data.h"
#include "town/devkit/flag_test_imports.h"

/* Read the selected table value between mode-one setup and completion calls. */
s32 read_selected_table_value(void) {
    s32 entry_value;
    s32 entry_index;

    propagate_indexed_flag_pair(1);
    entry_index = devkit_cursor_state;
    entry_value = devkit_cursor_slot_table[entry_index][0].unk_04;
    trigger_selected_entry_operation(entry_index, 1);
    func_807007D8(1);
    return entry_value;
}
