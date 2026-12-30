#include "common.h"
#include "slus.h"
#include "town/shop/item.h"
#include "shared/item_menu.h"

/* Releases and clears the label objects of the two item-row groups (parts 16-25 and 26-35). */
void clear_item_menu_entry_groups(ItemMenuPart **parts) {
    s32 i;

    for (i = ITEM_PART_NAME_BASE; i < ITEM_PART_LABEL_BASE; i++) {
        flag_optional_object_for_removal(parts[i]->handler);
        parts[i]->handler = NULL;
    }
    for (i = ITEM_PART_LABEL_BASE; i < ITEM_PART_R2_MARKER; i++) {
        flag_optional_object_for_removal(parts[i]->handler);
        parts[i]->handler = NULL;
    }
}
