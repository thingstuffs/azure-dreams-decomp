#include "town/menu.h"

/*
 * Places ten objects in two columns of five, with X positions -48/80 and Y positions starting at
 * 22 in steps of 16.
 */
void arrange_ten_objects_in_menu_columns(ItemMenuPart **objects) {
    s32 objectIndex;

    for (objectIndex = 0; objectIndex < ITEM_MENU_PAGE_SIZE; objectIndex++) {
        objects[objectIndex]->position->x = (objectIndex / 5) * 128 - 48;
        objects[objectIndex]->position->y = (objectIndex % 5) * 16 + 22;
    }
}
