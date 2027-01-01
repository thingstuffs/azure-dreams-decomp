#include "common.h"
#include "sdk/libgte.h"
#include "dungeon/actor/phase_body.h"

/* Advance the object counters and wrapped phase according to its state. */
void update_object_phase_counters(ObjectPhaseBody *obj) {
    s16 phase;
    s32 offset;
    s32 tick;

    switch (obj->state) {
    case CYLINDER_ROTATE:
        offset = obj->angle_offset;
        tick = obj->ticks;
        offset += 2;
        tick++;
        obj->angle_offset = offset;
        obj->ticks = tick;
        return;
    case CYLINDER_SUMMIT_ROTATE:
        offset = obj->angle_offset;
        tick = obj->ticks;
        offset += 4;
        tick++;
        obj->angle_offset = offset;
        obj->ticks = tick;
        return;
    case CYLINDER_SCROLL:
        phase = obj->phase + 0x40;
        obj->phase = phase % 0x1C00;
        return;
    case CYLINDER_ROTATE_AND_OSCILLATE:
        obj->angle_offset += 8;
        phase = (rsin((s16)obj->ticks << 5) >> 1) + 0xC00;
        obj->ticks++;
        obj->phase = phase % 0x1C00;
        return;
    }
}
