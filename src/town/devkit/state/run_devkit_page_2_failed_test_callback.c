#include "common.h"
#include "town/devkit.h"
#include "town/devkit/state.h"
#include "town/scene.h"

/* Devkit flag-test entry: select page 2, then call the callback of the first failed value test. */
void run_devkit_page_2_failed_test_callback(void) {
    propagate_devkit_page_flag_pair(2);
    call_indexed_callback_failed_test();
}
