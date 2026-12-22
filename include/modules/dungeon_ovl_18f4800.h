#ifndef DUNGEON_OVL_18F4800_H
#define DUNGEON_OVL_18F4800_H
#include "shared/sprite_part_command.h"
#include "modules/dungeon_native_abi.h"
#include "shared/entity.h"
#include "dungeon/effect/particle.h"
struct ReturningParticleBody;
struct Actor33;
void update_actor_effect_particles_and_cleanup(struct Actor33 *, ObjectPosition *, SpriteFrameState *);
s32 draw_actor_effect_points(struct ReturningParticleBody *particle, ObjectPosition *position);
void accelerate_particle_toward_source(struct ReturningParticleBody *motion, ObjectPosition *position);
void create_accelerating_return_particle(ObjectNodeHeader *, s32, s32, s32, s32, s32, s32);
extern const UnalignedDirectionSteps dungeon_18f4800_offsets;
extern s16 actor_effect_particle_update_flag[5];

void fade_and_rotate_timed_effect(TimedEffectBody *, ObjectPosition *, SpriteFrameState *);

#endif
