#include "common.h"
#include "shared/object_flags.h"
#include "dungeon/monster/baloon.h"

typedef struct {
    s32 x;
    s32 y;
    s32 z;
    s32 dx;
    s32 dy;
    s32 dz;
} Motion;


/* Advance and damp motion, fade the primitive, and flag the effect when its timer expires. */
void advance_damped_fading_effect(DirectionalRandomVelocityEffectBody *effect, ObjectPosition *motion, SpriteFrameState *primitive) {
    s32 intensity;
    s16 ticks_left;

    motion->x.v += motion->velocity_x.v;
    motion->y.v += motion->velocity_y.v;
    motion->z.v += motion->velocity_z.v;
    motion->velocity_x.v /= 2;
    motion->velocity_y.v /= 2;
    motion->velocity_z.v /= 2;

    intensity = (effect->lifetime << 7) /
               effect->lifetime_divisor;
    primitive->color.c.b = intensity;
    primitive->color.c.g = intensity;
    primitive->color.c.r = intensity;

    ticks_left = *(u16 *)((u8 *)effect + 0xC) - 1;
    effect->lifetime = ticks_left;
    if ((ticks_left << 16) <= 0) {
        *(u16 *)((u8 *)effect - 2) |= NODE_REMOVE;
        object_flag_block.flags |= OBJECT_REMOVE_PENDING;
    }
}
