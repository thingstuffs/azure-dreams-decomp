#include "common.h"
#include "town/devkit.h"
#include "town/devkit/shop_selection_data.h"

/* Return the address of the first script of the current mode; the caller's script jumps to it. */
s32 get_first_script_for_mode(void) {
    return devkit_shop_current_values[devkit_shop_current_indices[devkit_shop_selection]];
}
