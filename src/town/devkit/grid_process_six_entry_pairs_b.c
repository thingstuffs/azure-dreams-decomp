#include "common.h"
#include "town/devkit.h"
#include "town/devkit/flag_test_imports.h"

/* Pass six consecutive pairs of 16-bit table values to func_807006FC. */
void grid_process_six_entry_pairs_b(void) {
    s32 pair;

    for (pair = 1; pair < 7; pair++) {
        func_807006FC(devkit_overlay_page.flag_pairs[pair][0]);
        func_807006FC(devkit_overlay_page.flag_pairs[pair][1]);
    }
}
