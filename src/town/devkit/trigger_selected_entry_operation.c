#include "town/devkit/shop_selection_data.h"
#include "common.h"
#include "town/shop/state.h"
#include "town/devkit.h"
#include "town/data.h"

/* Call set_linked_flag_80700cd0 with 0x278 when the selected entry has bit zero set. */
void trigger_selected_entry_operation(s32 row, s32 column) {
    if (devkit_cursor_slot_table[row][column].flags & 1) {
        set_linked_flag_80700cd0(0x278);
    }
}
