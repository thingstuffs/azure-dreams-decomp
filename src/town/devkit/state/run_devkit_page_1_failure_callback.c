#include "common.h"
#include "town/devkit.h"

/* Page 1 of the flag test: settle the page's flag pair and call the callback for its first clear flag. */
void run_devkit_page_1_failure_callback(void) {
    propagate_devkit_page_flag_pair(1);
    call_page_1_callback_at_first_clear_flag();
}
