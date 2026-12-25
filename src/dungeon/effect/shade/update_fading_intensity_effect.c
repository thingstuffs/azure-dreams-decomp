#include "common.h"
#include "shared/object_flags.h"
#include "dungeon/effect/shade.h"

/* Advance the object timer, update intensity and cycling values, and mark completion at 48 ticks. */
void update_fading_intensity_effect(MotionCopyQuadBody *obj)
{
    s16 timer;

    obj->owner->active_child_count++;
    obj->timer++;
    timer = obj->timer;

    if (timer >= 0x30) {
        NODE_MARK_REMOVE(obj);
        return;
    }

    if (timer < 0x10) {
        obj->intensity = (u8)obj->timer * 8;
    } else if (timer < 0x20) {
        obj->intensity = 0x80;
    } else {
        obj->intensity = -0x80 - ((timer - 0x20) * 8);
    }

    switch (obj->timer % 4) {
    case 0:
        obj->clut = CLUT_ID(240, 503);
        break;
    case 1:
        obj->clut = CLUT_ID(0, 504);
        break;
    case 2:
        obj->clut = CLUT_ID(16, 504);
        break;
    case 3:
        obj->clut = CLUT_ID(32, 504);
        break;
    }
}
