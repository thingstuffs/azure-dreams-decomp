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

/* Body of the spell node: a pulsing sprite that flies from the caster to the caster's target. */
typedef struct PulsingOrbSpell {
    SpellEffectHeader effect;
    u8 reserved_0c[0x6C];
    s16 target_height;
    u8 flags;
    s8 flight_ticks;
    u8 reserved_7c[2];
    s16 direction;
    u8 reserved_80[2];
    s16 timer;
    u8 reserved_84[4];
    s16 initial_ticks;
    s16 ticks_squared;
    u8 reserved_8c[4];
    s16 shrinking;
    s16 pulse_ticks;
    s16 pulse_period;
    u16 pulse_step;
    u8 reserved_98[4];
    s16 flash_done;
    u8 reserved_9e[4];
    SpritePartTexture part;
    u8 reserved_ae[0xC];
    s8 next_tile_x;
    s8 next_tile_y;
} PulsingOrbSpell;

/* Body of the three child effects update_pulsing_orb_spell creates on the target: each is allocated with
 * flags 0x212 (body 0xC8 bytes) and filled through one local of this type, and each updater reads part of it:
 * the value ramp (update_timed_value_ramp_effect), the rectangle (update_timed_rectangle_effect) and the
 * grayscale fade sparks (update_grayscale_fade_effect). */
typedef struct OrbChildEffect {
    s16 state; /* rectangle: 0 on its first update (which clears sprite flag 0x80), 1 while it draws, 2 when done */
    s16 ticks; /* ramp: lifetime 120, counted down, removed at 0; fade spark: lifetime 20, compared with age;
                * rectangle: frames drawn, counted up to 100 */
    s16 age; /* fade spark: updates so far, compared with ticks to end it; the creator zeroes it */
    u8 reserved_06[4];
    s16 interval; /* fade spark: fade-in length 10 (brightness rises over it, falls over the rest of ticks);
                   * ramp: counts updates 0, 1, then one more value starts rising; the creator sets 0 for the ramp and the rectangle */
    s16 count; /* ramp: how many of values rise, one more every second update, at most 32; zeroed by the creator
                * for the ramp and the rectangle; the rectangle does not read it */
    u8 reserved_0e[0x10];
    s16 frame; /* fade spark and ramp: animation cell 0..7 of a four by two sheet; each step moves the texture
                * origin of parts[0] */
    SpritePartTexture parts[2]; /* the texture parts the child's sprite draws (its source points here) */
    ActorRecord *caster; /* rectangle: the caster */
    ActorRecord *target; /* rectangle: the caster's target */
    PulsingOrbSpell *spell; /* rectangle: the orb spell; its flash_done is set when the rectangle ends */
    struct OrbChildEffect *reserved_44;
    struct OrbChildEffect *ramp; /* rectangle: the ramp child's body, handed to the clipped draw */
    u8 reserved_4c[4];
    u8 values[60]; /* ramp: cleared by the creator; the first count values rise by 2 per update */
    s16 ramp_level; /* ramp: its updater adds 200 per update */
    s16 value_8e; /* ramp: 200 from the creator; not read by these updaters */
} OrbChildEffect;

/* Updates a timed rectangle effect, fading its color in and out and marking completion. */
void *allocate_list_node(s32, void *);

extern u8 D_80020000[];
s32 random_sign(void);
struct ObjectPosition;
void lift_particle_above_terrain_and_age(ParticleWork *work, struct ObjectPosition *position);
struct ObjectNodeHeader;
void spawn_linked_effect_particle(struct ObjectNodeHeader *owner, s32 age, s32 color, s32 lifetime, s16 dx, s16 dy, s16 dz);
void update_grayscale_fade_effect(OrbChildEffect *effect, ObjectPosition *position, SpriteFrameState *sprite);
void update_timed_value_ramp_effect(void *object_ptr);
void update_timed_rectangle_effect(OrbChildEffect *effect, ObjectPosition *unused, SpriteFrameState *sprite);
#endif
