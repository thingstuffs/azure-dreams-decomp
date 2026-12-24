#include "town/scene/entry_flag_queries.h"
#include "common.h"
#include "town/scene/flags.h"
#include "town/devkit/flag_test_imports.h"



/* Call set_indexed_flag_80000BC8 when the selected entry has bit 0 set. */
void call_entry_has_bit_0(s32 row, s32 column) {
    if (devkit_low_group_slot_ready_table[row][column].flags & 1) {
        set_indexed_flag_80000BC8(0x278);
    }
}
