#include "town/shop.h"

/* Position ten objects in two columns of five. */
void arrange_ten_objects_in_columns(ItemMenuPart **objects) {
    s32 objectIndex;

    for (objectIndex = 0; objectIndex < 10; objectIndex++) {
        objects[objectIndex]->position->x = (objectIndex / 5) * 128 + 88;
        objects[objectIndex]->position->y = (objectIndex % 5) * 16 + 136;
    }
}
