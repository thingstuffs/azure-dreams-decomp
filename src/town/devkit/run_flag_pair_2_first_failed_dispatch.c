#include "common.h"
#include "town/devkit.h"
#include "town/scene.h"

/* Devkit flag-test entry: propagate flag pair 2, then dispatch the first failed entry of the second list. */
void run_flag_pair_2_first_failed_dispatch(void) {
    propagate_devkit_flag_pair(2);
    dispatch_first_failed_entry_b();
}
