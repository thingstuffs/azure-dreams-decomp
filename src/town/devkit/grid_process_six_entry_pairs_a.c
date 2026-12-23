#include "town/shop/state.h"
#include "town/devkit/list_methods_data.h"
#include "common.h"
#include "town/devkit.h"

/* Process six pairs of 16-bit table entries starting at byte offset four. */
void grid_process_six_entry_pairs_a(void) {
    s32 pair;

    for (pair = 1; pair < 7; pair++) {
        clear_indexed_flag_bit_unless(devkit_flag_id_pairs[pair][0]);
        clear_indexed_flag_bit_unless(devkit_flag_id_pairs[pair][1]);
    }
}
