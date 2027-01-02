#ifndef DUNGEON_SPELL_LOBLIND_H
#define DUNGEON_SPELL_LOBLIND_H
struct ObjectPosition;
struct SpriteFrameState;
#include "shared/sprite_part_command.h"
#include "dungeon/effect/sprite/unaligned_direction_steps.h"
#include "shared/entity.h"
#include "dungeon/effect/particle.h"
struct ReturningParticleBody;
struct LoBlindSpell;
void update_loblind_spell(struct LoBlindSpell *, ObjectPosition *, SpriteFrameState *);
s32 draw_actor_effect_points(struct ReturningParticleBody *particle, struct ObjectPosition *position,
                             struct SpriteFrameState *unused_sprite);
void accelerate_particle_toward_source(struct ReturningParticleBody *motion, ObjectPosition *position);
void create_accelerating_return_particle(ObjectNodeHeader *, s32, s32, s32, s32, s32, s32);
extern const UnalignedDirectionSteps loblind_direction_steps;
extern s16 actor_effect_particle_update_flag[5];

void fade_and_rotate_timed_effect(TimedEffectBody *, ObjectPosition *, SpriteFrameState *);

#endif
