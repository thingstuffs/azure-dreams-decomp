#include "common.h"
#include "town/menu.h"
#include "town/shop/resource_entry_initialization_g01156.h"

/* Position the selected entry and the adjacent indicator in the storage menu. */
void set_alternate_menu_entry_coordinates(StorageMenuObject *object) {
    s32 digit;
    s32 row;
    ItemMenuPart **parts;

    digit = object->owner_body->groups[1].selection % 10;
    row = digit / 5;
    object->parts[4]->position->x = (row << 7) - 0x38;
    object->parts[4]->position->y = ((digit - (row * 5)) << 4) + 8;
    parts = object->parts;
    parts[5]->position->x = parts[4]->position->x + 0x38;
    parts = object->parts;
    parts[5]->position->y = parts[4]->position->y - 9;
}
