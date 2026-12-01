#ifndef DUNGEON_ACTOR_SALAM_PARTICLES_H
#define DUNGEON_ACTOR_SALAM_PARTICLES_H

#include "common.h"
#include "shared/entity.h"
#include "shared/object_node.h"

void spawn_salam_particles(ObjectNodeHeader *source, s16 effect_param, s32 render_param);
extern void advance_particle_motion_with_floor_collision(void *object, ObjectPosition *motion);

#endif
