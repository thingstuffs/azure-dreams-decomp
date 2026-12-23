#ifndef DUNGEON_ACTOR_SALAM_PARTICLES_H
#define DUNGEON_ACTOR_SALAM_PARTICLES_H

#include "common.h"
#include "shared/entity.h"
#include "shared/object_node.h"

typedef struct SalamParticleBody {
    u8 pad_00[0x96];
    s16 lifetime;
    u8 pad_98[0x18];
    s16 effect_param;
} SalamParticleBody;

void spawn_salam_particles(ObjectNodeHeader *parent, s16 effect_param, s32 render_param);
extern void advance_particle_motion_with_floor_collision(SalamParticleBody *particle, ObjectPosition *motion);

#endif
