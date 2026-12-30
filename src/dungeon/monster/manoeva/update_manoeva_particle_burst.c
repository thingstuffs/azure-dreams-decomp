#include "common.h"
#include "dungeon/monster/manoeva.h"
#include "shared/object_flags.h"

/*
 * Decrements the signed lifetime and flags removal when it expires; otherwise fades RGB toward
 * zero using the remaining ticks, integrates motion, and adds Z acceleration 0x60000.
 */
void update_manoeva_particle_burst(ManoevaParticleBurstBody *effect, ObjectPosition *position,
                                   SpriteFrameState *sprite) {
    s16 ticks_left;
    u8 intensity;

    ticks_left = --effect->lifetime;
    if (ticks_left <= 0) {
        NODE_MARK_REMOVE(effect);
        return;
    }

    intensity = sprite->color.c.r;
    intensity -= intensity / ticks_left;
    sprite->color.c.r = intensity;
    sprite->color.c.g = intensity;
    sprite->color.c.b = intensity;

    position->x.v += position->velocity_x.v;
    position->y.v += position->velocity_y.v;
    position->z.v += position->velocity_z.v;
    position->velocity_z.v += WORLD_UNITS(6);
}
