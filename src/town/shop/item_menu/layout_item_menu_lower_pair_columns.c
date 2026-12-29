#include "common.h"
#include "shared/item_menu.h"
#include "town/shop/item.h"

// Position ten objects in two columns of five rows.
void layout_item_menu_lower_pair_columns(ItemMenuPart **parts)
{
    s32 objectIndex;

    for (objectIndex = ITEM_PART_LABEL_BASE; objectIndex < ITEM_PART_LABELS_END; objectIndex++) {
        parts[objectIndex]->position->x = ((objectIndex - ITEM_PART_LABEL_BASE) / 5) * 128 + 88;
        parts[objectIndex]->position->y = ((objectIndex - ITEM_PART_LABEL_BASE) % 5) * 16 + 136;
    }
}
