#include "common.h"
#include "town/devkit.h"
#include "town/data.h"

/* Start the list: settle the flags of pairs 0 and 1, advance to the first row whose flag is clear, keep that row as the cursor and
 * rebuild the list for it. */
s32 reset_cursor_and_redraw_list(void) {
    s32 list_length;

    propagate_indexed_flag_pair(0);
    clear_table_flag_pair();
    list_length = dispatch_first_rejected_entry();
    devkit_cursor_state = list_length;
    redraw_busy_entry_list(list_length, devkit_redraw_argument);
    return devkit_cursor_state;
}
