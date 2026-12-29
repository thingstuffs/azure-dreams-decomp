#include "common.h"
#include "town/menu.h"
#include "town/shop/resource_entry_initialization_g01156.h"

/* Place the two parts of the storage menu's cursor at the selected slot. */
void position_storage_menu_cursor_pair(StorageMenuObject *object) {
    s32 digit;
    s32 column;
    ItemMenuPart **parts;

    digit = object->owner_body->groups[1].position % 10;
    column = digit / 5;
    object->parts[4]->position->x = (column << 7) - 0x38;
    object->parts[4]->position->y = ((digit - (column * 5)) << 4) + 8;
    parts = object->parts;
    parts[5]->position->x = parts[4]->position->x + 0x38;
    parts = object->parts;
    parts[5]->position->y = parts[4]->position->y - 9;
}
