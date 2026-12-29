#include "common.h"
#include "shared/item_menu.h"
#include "town/shop/item.h"

/* Places the selection cursor pair (parts 4 and 5) on the entry chosen by the last decimal digit
 * of the selected position: two columns of five rows. */
void position_item_menu_cursors(ItemMenuObject *object) {
    s32 slot;
    s32 column;

    slot = object->menu->position % ITEM_MENU_PAGE_SIZE;
    column = slot / 5;
    object->parts[ITEM_PART_CURSOR]->position->x = (column << 7) - 0x38;
    object->parts[ITEM_PART_CURSOR]->position->y = ((slot - column * 5) << 4) + 8;
    object->parts[ITEM_PART_SECOND_CURSOR]->position->x = object->parts[ITEM_PART_CURSOR]->position->x + 0x38;
    object->parts[ITEM_PART_SECOND_CURSOR]->position->y = object->parts[ITEM_PART_CURSOR]->position->y - 9;
}
