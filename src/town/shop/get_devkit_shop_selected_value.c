#include "common.h"
#include "town/shop.h"
#include "town/devkit/shop_selection_data.h"

/* Return the value picked by the index byte of the current selection. */
s32 get_devkit_shop_selected_value(void) {
    return devkit_shop_selected_values[devkit_shop_selected_indices[devkit_shop_selection]];
}
