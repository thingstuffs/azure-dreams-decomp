#include "town/devkit/list_methods_data.h"
#include "common.h"
#include "town/devkit.h"

/* Clear both flags of the pairs 1 to 6. */
void clear_six_flag_pairs(void) {
    s32 pair;

    for (pair = 1; pair < 7; pair++) {
        clear_indexed_flag(devkit_flag_id_pairs[pair].source);
        clear_indexed_flag(devkit_flag_id_pairs[pair].target);
    }
}
