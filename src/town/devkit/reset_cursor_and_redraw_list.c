#include "common.h"
#include "town/devkit.h"
#include "town/data.h"

/* Start the list: settle the flags of pairs 0 and 1, run the first unmarked row's callback, keep its result as the
 * cursor, mark the list busy and replace the callback keys of its rows. */
s32 reset_devkit_cursor_and_prepare_list(void) {
    s32 cursor_index;

    propagate_indexed_flag_pair(0);
    clear_table_flag_pair();
    cursor_index = dispatch_first_clear_flag_row();
    devkit_cursor_state = cursor_index;
    mark_devkit_list_busy_and_remap_callbacks(cursor_index, devkit_redraw_argument);
    return devkit_cursor_state;
}
