#include "common.h"
#include "slus.h"
#include "town/shop/item.h"
#include "shared/item_menu.h"

/* Releases and clears the label objects of the two item-row groups (parts 16-25 and 26-35). */
void clear_item_menu_entry_groups(ItemMenuPart **parts) {
    s32 i;

    for (i = 16; i < 26; i++) {
        flag_optional_object_for_removal(parts[i]->handler);
        parts[i]->handler = 0;
    }
    for (i = 26; i < 36; i++) {
        flag_optional_object_for_removal(parts[i]->handler);
        parts[i]->handler = 0;
    }
}
