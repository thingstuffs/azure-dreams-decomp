#include "common.h"
#include "shared/item_menu.h"
#include "town/shop/item.h"

// Arrange ten objects in two columns of five rows.
void layout_item_menu_upper_pair_columns(ItemMenuPart **parts)
{
    s32 layoutIndex;

    for (layoutIndex = ITEM_PART_ICON_BASE; layoutIndex < ITEM_PART_NAME_BASE; layoutIndex++) {
        parts[layoutIndex]->position->x = ((layoutIndex - ITEM_PART_ICON_BASE) / 5) * 128 + -48;
        parts[layoutIndex]->position->y = ((layoutIndex - ITEM_PART_ICON_BASE) % 5) * 16 + 22;
    }
}
