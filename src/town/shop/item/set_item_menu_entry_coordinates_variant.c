/* The same steps as set_item_menu_entry_coordinates, for a storage menu, whose source keeps the page record at +0x1C. */
#include "common.h"
#include "shared/item_menu.h"
#include "town/shop/storage_page.h"
#include "town.h"

/* Places the selection cursor pair (parts 4 and 5) on the entry chosen by the last decimal digit
 * of the selected position: two columns of five rows. */
void set_item_menu_entry_coordinates_variant(AlternateStorageOwner *object) {
    s32 slot;
    s32 column;

    slot = object->source->page.position % 10;
    column = slot / 5;
    object->parts[4]->position->x = (column << 7) - 0x38;
    object->parts[4]->position->y = ((slot - column * 5) << 4) + 8;
    object->parts[5]->position->x = object->parts[4]->position->x + 0x38;
    object->parts[5]->position->y = object->parts[4]->position->y - 9;
}
