#include "common.h"
#include "shared/item_menu.h"
#include "town/shop/item.h"

/* Arrange the ten objects in two columns of five. */
void layout_item_menu_lower_item_columns(ItemMenuPart **parts) {
    s32 layoutIndex;

    for (layoutIndex = ITEM_PART_NAME_BASE; layoutIndex < ITEM_PART_LABEL_BASE; layoutIndex++) {
        parts[layoutIndex]->position->x = ((layoutIndex - ITEM_PART_NAME_BASE) / 5) * 128 + 96;
        parts[layoutIndex]->position->y = ((layoutIndex - ITEM_PART_NAME_BASE) % 5) * 16 + 136;
    }
}
