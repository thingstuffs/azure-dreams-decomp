#include "town/person/object_setup.h"
#include "sdk/libgte.h"
#include "town/person/position.h"

/* Returns the heading from origin to the point x, y; each difference is kept at -32767 or more. */
s16 get_heading_to_point(s32 x, s32 y, ObjectPosition *origin) {
    s32 x_delta;
    s32 y_delta;
    s32 clamped_y_delta;
    s32 minimum;
    s32 clamped_x_delta;

    x <<= 16;
    x_delta = x - origin->x.v;
    y_delta = (y << 16) - origin->y.v;
    minimum = 0x80010000;

    if (x_delta > minimum) {
        clamped_x_delta = x_delta;
    } else {
        clamped_x_delta = minimum;
    }
    if (y_delta > minimum) {
        clamped_y_delta = y_delta;
    } else {
        clamped_y_delta = minimum;
    }
    return ratan2(clamped_x_delta, clamped_y_delta);
}
