#include "common.h"
#include "dungeon/monster/manoeva.h"
#include "shared/object_flags.h"


/*
 * Decrements the signed lifetime and flags removal when it expires; otherwise fades RGB toward
 * zero using the remaining ticks, integrates motion, and adds Z acceleration 0x60000.
 */
void update_manoeva_particle_burst(ManoevaParticleBurstBody *effect, ObjectPosition *motion, SpriteFrameState *sprite)
{
    u16 ticks_left;
    u8 intensity;

    ticks_left = --effect->lifetime;
    if ((s16)ticks_left <= 0) {
        NODE_MARK_REMOVE(effect);
        return;
    }

    intensity = sprite->color.c.r;
    intensity -= intensity / (s16)ticks_left;
    sprite->color.c.r = intensity;
    sprite->color.c.g = intensity;
    sprite->color.c.b = intensity;

    motion->x.v += motion->velocity_x.v;
    motion->y.v += motion->velocity_y.v;
    motion->z.v += motion->velocity_z.v;
    motion->velocity_z.v += 0x60000;
}
