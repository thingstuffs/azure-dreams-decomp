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

    slot = object->source->groups[ITEM_MOVE_MENU_ITEMS].position % 10;
    column = slot / 5;
    object->parts[4]->position->x = (column << 7) - 0x38;
    object->parts[4]->position->y = ((slot - column * 5) << 4) + 8;
    object->parts[5]->position->x = object->parts[4]->position->x + 0x38;
    object->parts[5]->position->y = object->parts[4]->position->y - 9;
}
