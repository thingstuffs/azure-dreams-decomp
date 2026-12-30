#ifndef DUNGEON_SPELL_LESLEEP_JITTERED_TRAIL_PARTICLES_H
#define DUNGEON_SPELL_LESLEEP_JITTERED_TRAIL_PARTICLES_H
#include "common.h"
#include "shared/object_flags.h"
#include "shared/entity.h"
#include "shared/object_node.h"
#include "dungeon/effect/sprite.h"
#include "sdk/rand.h"

#include "engine/node/allocation.h"
extern s16 pulsing_bolt_effect_updated;
void fade_jittered_particle(JitteredCountdownParticleBody *body);
void create_jittered_countdown_effect(
    ObjectNodeHeader *parent, s16 direction, u32 color, s16 brightness,
    s16 x_offset, s16 y_offset, s16 z_offset);
#endif
