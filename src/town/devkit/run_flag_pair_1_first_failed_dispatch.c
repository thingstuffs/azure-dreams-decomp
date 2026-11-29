#include "common.h"
#include "town/devkit.h"
#include "town/scene.h"

/* Devkit flag-test entry: propagate flag pair 1, then dispatch the first failed entry. */
void run_flag_pair_1_first_failed_dispatch(void) {
    propagate_devkit_flag_pair(1);
    dispatch_first_failed_entry();
}
