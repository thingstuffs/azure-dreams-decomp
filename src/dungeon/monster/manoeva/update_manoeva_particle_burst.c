#include "common.h"
#include "dungeon/monster/manoeva.h"
#include "shared/object_flags.h"


/*
 * Decrements the signed lifetime and flags removal when it expires; otherwise fades RGB toward
 * zero using the remaining ticks, integrates motion, and adds Z acceleration 0x60000.
 */
void update_manoeva_particle_burst(ManoevaParticleBurstBody *effect, ObjectPosition *motion, SpriteFrameState *color_data)
{
    u16 ticks_left;
    u8 intensity;

    ticks_left = effect->lifetime - 1;
    effect->lifetime = ticks_left;
    if ((s16)ticks_left <= 0) {
        NODE_HEADER(effect)->flags |= NODE_REMOVE;
        object_flag_block.flags |= OBJECT_REMOVE_PENDING;
        return;
    }

    intensity = color_data->color.c.r;
    intensity -= intensity / (s16)ticks_left;
    color_data->color.c.r = intensity;
    color_data->color.c.g = intensity;
    color_data->color.c.b = intensity;

    motion->x.v += motion->velocity_x.v;
    motion->y.v += motion->velocity_y.v;
    motion->z.v += motion->velocity_z.v;
    motion->velocity_z.v += 0x60000;
}
