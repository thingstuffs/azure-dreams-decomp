#include "common.h"
#include "town/devkit.h"

/* Devkit flag-test entry: propagate flag pair 3, then dispatch on the leading set flags of the id list. */
void run_flag_pair_3_leading_id_dispatch(void) {
    propagate_devkit_flag_pair(3);
    dispatch_by_leading_id_flags();
}
