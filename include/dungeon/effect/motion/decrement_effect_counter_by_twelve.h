#ifndef DUNGEON_OVL_7E711800_H
#define DUNGEON_OVL_7E711800_H
#include "common.h"
#include "shared/object_flags.h"
#include "shared/entity.h"
#include "shared/object_node.h"
#include "dungeon/effect/sprite.h"
#include "sdk/rand.h"

/* Creates an object with randomized position offsets and initializes its state and callbacks. */
#include "engine/node/allocation.h"
extern s16 pulsing_bolt_effect_updated;
void fade_jittered_particle(JitteredCountdownParticleBody *body);
void create_jittered_countdown_effect(
    ObjectNodeHeader *parent, s16 field_14_value, u32 color, s16 field_32_value,
    s16 x_offset, s16 y_offset, s16 z_offset);
#endif
