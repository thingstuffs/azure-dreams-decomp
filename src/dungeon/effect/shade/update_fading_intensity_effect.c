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
        NODE_HEADER(obj)->flags |= NODE_REMOVE;
        object_flag_block.flags |= OBJECT_REMOVE_PENDING;
        return;
    }

    if (timer < 0x10) {
        obj->intensity = (u8)obj->timer * 8;
    } else if (timer < 0x20) {
        obj->intensity = 0x80;
    } else {
        obj->intensity = -0x80 - ((timer - 0x20) * 8);
    }

    switch ((s16)obj->timer % 4) {
    case 0:
        obj->clut = 0x7DCF;
        break;
    case 1:
        obj->clut = 0x7E00;
        break;
    case 2:
        obj->clut = 0x7E01;
        break;
    case 3:
        obj->clut = 0x7E02;
        break;
    }
}
