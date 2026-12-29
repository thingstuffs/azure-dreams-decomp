#include "common.h"
#include "town/shop.h"


/* Moves the first color channel toward neutral gray and copies it to the other two. */
void ease_rgb_to_neutral_gray(StorageMenuObject *object) {
    s32 channel_value;
    s32 blended_value;
    s32 target_delta;

    channel_value = object->display.fields.color.c.r;
    target_delta = COLOR_NEUTRAL_LEVEL - channel_value;
    if (target_delta < 0) {
        target_delta += 3;
        blended_value = channel_value + (target_delta >> 2);
        object->display.fields.color.c.r = blended_value;
        channel_value = blended_value;
    } else {
        blended_value = channel_value + (target_delta >> 2);
        object->display.fields.color.c.r = blended_value;
        channel_value = blended_value;
    }
    object->display.fields.color.c.g = blended_value;
    object->display.fields.color.c.b = channel_value;
}
