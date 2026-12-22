#include "common.h"
#include "town/devkit.h"
#include "town/devkit/shop_selection_data.h"

/* Return the second table's value for the current selection. */
s32 get_shop_second_table_value(void) {
    return devkit_shop_second_values[devkit_shop_second_indices[devkit_shop_selection]];
}
