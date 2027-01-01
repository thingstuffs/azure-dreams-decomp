#include "common.h"
#include "town/menu.h"
#include "town/menu/storage/item_transfer_menu.h"

/* Place the two parts of the storage menu's cursor at the selected slot. */
void position_storage_menu_cursor_pair(StorageMenuObject *object) {
    s32 digit;
    s32 column;
    ItemMenuPart **parts;

    digit = object->owner_body->groups[ITEM_MOVE_MENU_STORAGE].selected_index % ITEM_MENU_PAGE_SIZE;
    column = digit / 5;
    object->parts[ITEM_PART_CURSOR]->position->x = (column << 7) - 56;
    object->parts[ITEM_PART_CURSOR]->position->y = ((digit - (column * 5)) << 4) + 8;
    parts = object->parts;
    parts[ITEM_PART_SECOND_CURSOR]->position->x = parts[ITEM_PART_CURSOR]->position->x + 56;
    parts = object->parts;
    parts[ITEM_PART_SECOND_CURSOR]->position->y = parts[ITEM_PART_CURSOR]->position->y - 9;
}
