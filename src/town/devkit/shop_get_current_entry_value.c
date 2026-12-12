#include "common.h"
#include "town/devkit.h"
#include "town/devkit/shop_selection_data.h"

/* Return the table value indexed by the current signed byte entry. */
s32 shop_get_current_entry_value(void) {
    DevkitShopChoices *table = (DevkitShopChoices *)(devkit_globals_page + 0x1F88);
    s32 index = table->indices[devkit_shop_selection];

    return *(s32 *)(devkit_globals_page + (index << 2) + 0x1F88);
}
