#include "common.h"
#include "shared/object_flags.h"
#include "dungeon/effect/shade.h"
#include "dungeon/effect.h"

enum {
    MOTION_COPY_USE_BASE = 0,
    MOTION_COPY_USE_LEFT = 1,
    MOTION_COPY_USE_MIDDLE = 2,
    MOTION_COPY_USE_RIGHT = 3
};

/* Advance the object timer, update intensity and cycling values, and mark completion at 48 ticks. */
void update_fading_intensity_effect(MotionCopyQuadBody *obj)
{
    s16 timer;

    obj->owner->child_updates++;
    obj->timer++;
    timer = obj->timer;

    if (timer >= 0x30) {
        NODE_MARK_REMOVE(obj);
        return;
    }

    if (timer < 0x10) {
        obj->intensity = (u8)obj->timer * 8;
    } else if (timer < 0x20) {
        obj->intensity = COLOR_NEUTRAL_LEVEL;
    } else {
        obj->intensity = -0x80 - ((timer - 0x20) * 8);
    }

    switch (obj->timer % RAMP_CLUT_PALETTE_COUNT) {
    case MOTION_COPY_USE_BASE:
        obj->clut = CLUT_ID(DUNGEON_EFFECT_CLUT_X, DUNGEON_EFFECT_CLUT_Y);
        break;
    case MOTION_COPY_USE_LEFT:
        obj->clut = CLUT_ID(EFFECT_PALETTE_BASE_X, EFFECT_PALETTE_ROW_Y);
        break;
    case MOTION_COPY_USE_MIDDLE:
        obj->clut = CLUT_ID(16, EFFECT_PALETTE_ROW_Y);
        break;
    case MOTION_COPY_USE_RIGHT:
        obj->clut = CLUT_ID(32, EFFECT_PALETTE_ROW_Y);
        break;
    }
}
