#include "town/shop.h"

/* Position ten objects in two columns of five. */
void arrange_ten_objects_in_columns(ItemMenuPart **objects) {
    s32 objectIndex = 0;

    do {
        objects[objectIndex]->position->x = (objectIndex / 5) * 128 + 88;
        objects[objectIndex]->position->y = (objectIndex % 5) * 16 + 136;
        objectIndex++;
    } while (objectIndex < 10);
}
