#include "common.h"
#include "town/devkit.h"
#include "town/devkit/shop_selection_data.h"

/* Return the value at 0x1FA8 selected by the current signed index at 0x1FB4. */
s32 get_shop_third_table_value(void) {
    DevkitShopChoices *table = (DevkitShopChoices *)(devkit_globals_page + 0x1FA8);
    s32 index = table->indices[devkit_shop_selection];

    return *(s32 *)(devkit_globals_page + (index << 2) + 0x1FA8);
}
