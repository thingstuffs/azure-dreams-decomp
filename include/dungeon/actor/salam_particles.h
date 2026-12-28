#ifndef DUNGEON_ACTOR_SALAM_PARTICLES_H
#define DUNGEON_ACTOR_SALAM_PARTICLES_H

#include "common.h"
#include "shared/entity.h"
#include "shared/object_node.h"

typedef struct SalamParticleBody {
    /* PAD: Bytes 0x00-0x95, 0x98-0xAF keep the body layout.
     * Nothing uses them after the node is cleared. Observed from creation to removal. */
    u8 pad_00[0x96];
    s16 lifetime;
    u8 pad_98[0x18];
    s16 source_facing;
} SalamParticleBody;

void spawn_salam_particles(ObjectNodeHeader *parent, s16 effect_param, s32 render_param);
extern void advance_particle_motion_with_floor_collision(SalamParticleBody *particle, ObjectPosition *motion);

#endif
