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
/* extern */

/* Return a random sign of either -1 or 1. */
typedef struct { u8 pad[0x32]; s16 lifetime; } ParticleWork;
typedef union { s32 word; struct { u16 low; s16 high; } half; } ParticleFixed;
typedef struct { u16 pad0, x, pad4, y; ParticleFixed z; } ParticlePosition;

/* Raise a particle below terrain, then retire it when its lifetime expires. */
typedef struct { u16 pad0, x, pad4, y, pad8, z; } ParticleVector;
typedef struct { s32 x, y, z; } ParticleOffsets;
typedef struct { u8 pad0[8]; s32 color; u8 padC[8]; u16 age; u8 pad16[0x1C]; u16 lifetime; } NewParticleWork;



/* Updates a timed rectangle effect, fading its color in and out and marking completion. */
void *allocate_list_node(s32, void *);

extern u8 D_80020000[];
s32 random_sign(void);
struct ObjectPosition;
void lift_particle_above_terrain_and_age(ParticleWork *work, struct ObjectPosition *position);
struct ObjectNodeHeader;
void spawn_linked_effect_particle(struct ObjectNodeHeader *owner, s32 age, s32 color, s32 lifetime, s16 dx, s16 dy, s16 dz);
void update_grayscale_fade_effect(OrbChildEffect *effect, ObjectPosition *position, SpriteFrameState *sprite);
void update_timed_value_ramp_effect(OrbChildEffect *effect);
void update_timed_rectangle_effect(OrbChildEffect *effect, ObjectPosition *unused, SpriteFrameState *sprite);
#endif
