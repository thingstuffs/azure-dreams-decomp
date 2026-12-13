#ifndef DUNGEON_OVL_190D6A4_H
#define DUNGEON_OVL_190D6A4_H
#include "common.h"
#include "m2c_compat.h"
#include "shared/object_flags.h"
#include "sdk/libc.h"
#include "dungeon/level.h"
#include "dungeon/effect/rectangle_effect_updated_data.h"
#include "dungeon/effect/spell_effect.h"
#include "shared/sprite_part_command.h"
#include "shared/dungeon_effect_views.h"

typedef struct { u16 pad0, x, pad4, y, pad8, z; } ParticleVector;
struct ObjectNodeHeader *allocate_list_node(s32, void *);

extern u8 D_80020000[];
s32 random_sign(void);
struct ObjectPosition;
/* Raise the point until its brightness reaches zero. */
void lift_particle_above_terrain_and_age(PointRecord *work, struct ObjectPosition *position);
struct ObjectNodeHeader;
void spawn_linked_effect_particle(struct ObjectNodeHeader *owner, s32 direction, s32 color, s32 brightness, s16 dx, s16 dy, s16 dz);
void update_grayscale_fade_effect(OrbChildEffect *effect, ObjectPosition *position, SpriteFrameState *sprite);
void update_timed_value_ramp_effect(OrbChildEffect *effect);
void update_timed_rectangle_effect(OrbChildEffect *effect, ObjectPosition *unused, SpriteFrameState *sprite);
#endif
