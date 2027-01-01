/* The same steps as position_item_menu_cursors, for a storage menu, whose source keeps the page record at +0x1C. */
#include "common.h"
#include "shared/item_menu.h"
#include "town/shop/storage_page.h"
#include "town.h"

/* Places the selection cursor pair (parts 4 and 5) on the entry chosen by the last decimal digit
 * of the selected position: two columns of five rows. */
void position_alternate_storage_cursors(AlternateStorageOwner *object) {
    s32 slot;
    s32 column;

    slot = object->source->groups[ITEM_MOVE_MENU_ITEMS].selected_index % ITEM_MENU_PAGE_SIZE;
    column = slot / 5;
    object->parts[ITEM_PART_CURSOR]->position->x = (column << 7) - 56;
    object->parts[ITEM_PART_CURSOR]->position->y = ((slot - column * 5) << 4) + 8;
    object->parts[ITEM_PART_SECOND_CURSOR]->position->x = object->parts[ITEM_PART_CURSOR]->position->x + 56;
    object->parts[ITEM_PART_SECOND_CURSOR]->position->y = object->parts[ITEM_PART_CURSOR]->position->y - 9;
}
