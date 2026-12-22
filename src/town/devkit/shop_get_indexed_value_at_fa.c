#include "common.h"
#include "town/devkit.h"
#include "town/devkit/shop_selection_data.h"

/* Return the third table's value for the current selection. */
s32 get_shop_third_table_value(void) {
    return devkit_shop_third_values[devkit_shop_third_indices[devkit_shop_selection]];
}
