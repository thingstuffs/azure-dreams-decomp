#include "common.h"
#include "town/devkit.h"
#include "town/devkit/state.h"

/* Devkit flag-test entry: select page 1, then call the callback of the first failed test. */
void run_devkit_page_1_failure_callback(void) {
    propagate_devkit_page_flag_pair(1);
    call_devkit_callback_at_first_failure();
}
