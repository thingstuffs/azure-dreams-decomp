#include "common.h"
#include "town/shop.h"

/* Moves the first color channel toward neutral gray and copies it to the other two. */
void ease_rgb_to_neutral_gray(StorageMenuObject *object) {
    s32 delta = COLOR_NEUTRAL_LEVEL - object->display.fields.color.c.r;

    object->display.fields.color.c.r += delta / 4;
    object->display.fields.color.c.g = object->display.fields.color.c.r;
    object->display.fields.color.c.b = object->display.fields.color.c.r;
}
