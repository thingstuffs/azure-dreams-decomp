#include "common.h"
#include "town/devkit.h"
#include "town/scene.h"

/* Page 2 of the flag test: settle the page's flag pair and return the result of the callback for its first clear flag. The script
 * jumps on the result. */
s32 run_devkit_page_2_failed_test_callback(void) {
    propagate_devkit_page_flag_pair(2);
    return call_page_2_callback_at_first_clear_flag();
}
