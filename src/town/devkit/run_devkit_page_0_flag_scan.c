#include "common.h"
#include "town/devkit.h"

/* Page 0 of the flag test: settle the page's flag pair, clear the flags of the other pages and call the callback for the flags of
 * the list. */
s32 run_devkit_page_0_flag_scan(void) {
    propagate_devkit_page_flag_pair(0);
    clear_six_devkit_bitmap_bits();
    dispatch_devkit_callback_by_run_length();
    return 0;
}
