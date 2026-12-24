#include "common.h"
#include "town/devkit.h"

/* Set flag 0x24C when flags 0x20C and 0x268 are both clear; otherwise clear it. */
void update_combined_flag(void) {
    if ((test_indexed_flag(0x20C) == 0) && (test_indexed_flag(0x268) == 0)) {
        set_indexed_flag(0x24C);
        return;
    }
    clear_indexed_flag(0x24C);
}
