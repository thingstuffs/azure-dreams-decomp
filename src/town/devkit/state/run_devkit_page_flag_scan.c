#include "common.h"
#include "town/devkit.h"

/* Page 3 of the flag test: settle the page's flag pair and return the result of the callback for its flags. The script jumps on
 * the result. */
s32 run_devkit_page_3_flag_scan(void) {
    propagate_devkit_page_flag_pair(3);
    return dispatch_devkit_callback_by_run_length();
}

