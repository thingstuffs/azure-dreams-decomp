#include "common.h"
#include "town/devkit.h"
#include "town/devkit/shop_selection_data.h"

/* Return the table value indexed by the current signed byte entry. */
s32 shop_get_current_entry_value(void) {
    return devkit_shop_current_values[devkit_shop_current_indices[devkit_shop_selection]];
}
