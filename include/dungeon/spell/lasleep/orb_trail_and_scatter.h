#ifndef DUNGEON_SPELL_LASLEEP_ORB_TRAIL_AND_SCATTER_H
#define DUNGEON_SPELL_LASLEEP_ORB_TRAIL_AND_SCATTER_H
#include "common.h"
#include "shared/object_flags.h"
#include "sdk/libc.h"
#include "dungeon/level.h"
#include "dungeon/effect/rectangle_effect_updated_data.h"
#include "dungeon/effect/spell_effect.h"
#include "shared/sprite_part_command.h"
#include "shared/dungeon_effect_views.h"
#include "engine/node/allocation.h"

typedef struct {
    u16 pad0, x, pad4, y, pad8, z;
} ParticleVector;

s32 random_sign(void);
struct ObjectPosition;
/* Let the point sink to the terrain while its brightness drops by 8 a tick, and remove it at 0 or below. */
void fall_and_fade_rectangle_point(PointRecord *point, struct ObjectPosition *position);
struct ObjectNodeHeader;
void spawn_linked_effect_particle(struct ObjectNodeHeader *owner, s32 direction, s32 color, s32 brightness, s16 dx,
                                  s16 dy, s16 dz);
void update_grayscale_fade_effect(OrbChildEffect *effect, ObjectPosition *position, SpriteFrameState *sprite);
void update_timed_value_ramp_effect(OrbChildEffect *effect);
void update_timed_rectangle_effect(OrbChildEffect *effect, ObjectPosition *unused_position, SpriteFrameState *sprite);
#endif
