/* The same code as func_80875204, linked at another address. */
#include "common.h"
#include "town/devkit.h"
#include "town/map/state.h"
#include "town/devkit/flag_test_imports.h"

/* Devkit flag-test entry: select page 0, redraw the grid, then run the flag scan. */
s32 select_flag_test_page_and_redraw_grid(void) {
    propagate_devkit_flag_pair(0);
    clear_stored_id_bits();
    dispatch_by_leading_id_flags();
    return 0;
}
