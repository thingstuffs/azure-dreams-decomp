#ifndef DUNGEON_OVL_183A800_H
#define DUNGEON_OVL_183A800_H
struct CyclingOffsetParticleBody;
#include "shared/dungeon_effect_views.h"
#include "dungeon/effect/particle.h"
#include "shared/sprite_frame_state.h"
#include "common.h"
#include "modules/dungeon_native_abi.h"
#include "m2c_compat.h"
#include "shared/entity.h"
#include "shared/dungeon_moving_views.h"
#include "shared/object_node.h"
#include "dungeon/effect/spell_effect.h"
#include "sdk/libgte.h"
typedef struct {
    u8 pad0[2];
    s16 remaining;
    s16 unk_04;
} OffsetPalettedSpriteBody;
typedef struct {
    u8 pad0[2];
    s16 f2;
    u8 pad4[2];
    s16 f6;
    u8 pad8[2];
    s16 fa;
} D8181A8C0Vector;
typedef struct {
    u8 pad0[6];
    s16 f6;
    u8 pad8[4];
    u8 fc;
    u8 fd;
    u8 fe;
    u8 padf;
    s16 f10;
    s16 f12;
    u16 f14;
    u8 pad16[6];
    s16 f1c;
    s16 f1e;
} D8181A8C0Asset;
typedef struct {
    u8 pad0[8];
    D8181A8C0Vector *field8;
    D8181A8C0Asset *fieldc;
    void *field10;
} D8181A8C0Object;
typedef struct MotionState {
    unsigned char pad_00[2];
    u16 frames_left;
    unsigned char pad_04[20];
    s16 mode;
    s16 period;
    u16 tick;
    unsigned char pad_1E[0x3a];
    s32 x;
    s32 y;
    s32 z;
    s32 dx;
    s32 dy;
    s32 dz;
} MotionState;

/* Spell state for projectile travel, impact particles, and the delayed attack. */
typedef struct ProjectileBurstImpactBody {
    SpellEffectHeader spell;
    u8 pad_0C[0x6C];
    u16 unk_78;
    u8 unk_7A;
    s8 unk_7B;
    u8 pad_7C[0x2];
    s16 unk_7E;
    u8 pad_80[0x2];
    u16 unk_82;
    u16 unk_84;
    s16 unk_86;
    u8 pad_88[0x1A];
    s8 unk_A2;
    s8 unk_A3;
} ProjectileBurstImpactBody;

typedef struct S_80024BE8_13 {
    u8 pad_00[0x2];
    u16 unk_02;
    u8 pad_04[0x2];
    u16 unk_06;
    union { struct { s32 v; } at00; struct { u8 pad[0x2]; u16 v; } at02; } unk_08;   /* overlapping accesses */
} S_80024BE8_13;
typedef struct Pair16 {
    s16 x;
    u16 y;
} Pair16;
typedef struct PathBlock {
    Pair16 entries[8];
} PathBlock;
void select_record_entry_and_value(void *state, void *entries, short index);
void draw_transformed_sprite_with_clip_rect(void *, void *, void *, s32, s32);
extern s16 textured_effect_update_flag;
void animate_sprite_until_countdown_expires(OffsetPalettedSpriteBody *record_data, void *unused, void *update_data);
void create_offset_paletted_sprite(void *unused_context, ObjectPosition *origin, SpriteFrameState *unused_id, s16 offset_x, s16 offset_y, s16 offset_z);
s32 draw_shaded_point_chain(PointRecord *first_point, ObjectPosition *first_position);
void move_and_animate_sprite_until_expired(MotionState *state, ObjectPosition *position, SpriteFrameState *flags);
void advance_scattered_directional_particle(PointRecord *object, ObjectPosition *position);
void spawn_scattered_point_particle(ObjectNodeHeader *parent, s16 field_34, s32 field_28, s16 field_52, s16 offset_x, s16 offset_y, s16 offset_z);
void cycle_moving_effect_phase(struct CyclingOffsetParticleBody *object, ObjectPosition *position, SpriteFrameState *sprite);
void create_cycling_offset_particle(void *source, s32 offset_x, s32 offset_y, s32 offset_z, s16 effect_value);
/* Lifetime counter for the spawned projectile impact sprite. */
typedef struct TimedSpriteImpactBody {
    u8 pad_00[0x2];
    u16 timer;
} TimedSpriteImpactBody;
void grow_timed_sprite_effect(TimedSpriteImpactBody *state, ObjectPosition *unused, SpriteFrameState *target);

/* State, animation phase, and lifetime for the counter-driven moving effect. */
typedef struct CyclingOffsetParticleBody {
    u8 pad_00[0x2];
    u16 frames_left;
    u8 pad_04[0x18];
    s16 phase_ticks;
    s16 phase;
    SpritePartTexture part;
    u8 pad_2C[0x34];
    s32 rise_speed;
} CyclingOffsetParticleBody;

extern s32 cycling_offset_particle_sprite_source[];
extern u8 projectile_impact_sprite_source[];
#endif
