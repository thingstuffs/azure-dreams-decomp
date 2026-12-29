#include "common.h"
#include "town/devkit.h"

/* Set flag 0x24C when flags 0x20C and 0x268 are both clear; otherwise clear it. */
void update_combined_flag(void) {
    if ((test_indexed_flag(DEVKIT_SPECIAL_VALUE_READ) == 0) && (test_indexed_flag(DEVKIT_COMBINED_BLOCKER) == 0)) {
        set_indexed_flag(DEVKIT_COMBINED_READY);
        return;
    }
    clear_indexed_flag(DEVKIT_COMBINED_READY);
}
