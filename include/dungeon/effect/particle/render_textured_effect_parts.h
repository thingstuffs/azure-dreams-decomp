#ifndef DUNGEON_OVL_183A800_H
#define DUNGEON_OVL_183A800_H
struct ObjectPosition;
struct SpriteFrameState;
struct CyclingOffsetParticleBody;
#include "dungeon/effect/sprite/directional_entries.h"
#include "shared/dungeon_effect_views.h"
#include "dungeon/effect/particle.h"
#include "shared/sprite_frame_state.h"
#include "common.h"
#include "modules/dungeon_native_abi.h"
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
typedef struct MotionState {
    unsigned char pad_00[2];
    s16 frames_left;
    unsigned char pad_04[20];
    s16 mode;
    s16 period;
    s16 tick;
    unsigned char pad_1E[0x3a];
    s32 velocity_x;
    s32 velocity_y;
    s32 velocity_z;
    s32 accel_x;
    s32 accel_y;
    s32 accel_z;
} MotionState;

/* Spell state for projectile travel, impact particles, and the delayed attack. */
typedef struct ProjectileBurstImpactBody {
    /* PAD: Bytes 0x0C-0x77, 0x7C-0x7D, 0x80-0x81, 0x88-0xA1 keep the body layout. Nothing uses them after the node is cleared. */
    SpellEffectHeader spell;
    u8 pad_0C[0x6C];
    s16 target_height;
    u8 render_flags;
    s8 steps_left;
    u8 pad_7C[0x2];
    s16 direction_index;
    u8 pad_80[0x2];
    s16 phase_ticks;
    s16 animation_tick;
    s16 impact_step;
    u8 pad_88[0x1A];
    s8 next_tile_x;
    s8 next_tile_y;
} ProjectileBurstImpactBody;

extern s16 textured_effect_update_flag;
void animate_sprite_until_countdown_expires(OffsetPalettedSpriteBody *record_data, ObjectPosition *unused_position, SpriteFrameState *sprite);
void create_offset_paletted_sprite(ProjectileBurstImpactBody *unused_context, ObjectPosition *origin, SpriteFrameState *unused_sprite, s16 offset_x, s16 offset_y, s16 offset_z);
s32 draw_shaded_point_chain(PointRecord *first_point, struct ObjectPosition *first_position, struct SpriteFrameState *unused_sprite);
void move_and_animate_sprite_until_expired(MotionState *state, ObjectPosition *position, SpriteFrameState *sprite);
void advance_scattered_directional_particle(PointRecord *point, ObjectPosition *position);
void spawn_scattered_point_particle(ObjectNodeHeader *parent, s16 field_34, s32 field_28, s16 field_52, s16 offset_x, s16 offset_y, s16 offset_z);
void cycle_moving_effect_phase(struct CyclingOffsetParticleBody *object, ObjectPosition *position, SpriteFrameState *sprite);
void create_cycling_offset_particle(ObjectNodeHeader *source, s16 offset_x, s16 offset_y, s16 offset_z, s16 effect_value);
/* Lifetime counter for the spawned projectile impact sprite. */
typedef struct TimedSpriteImpactBody {
    u8 pad_00[0x2];
    s16 timer;
} TimedSpriteImpactBody;
void grow_timed_sprite_effect(TimedSpriteImpactBody *body, ObjectPosition *unused_position, SpriteFrameState *sprite);

/* State, animation phase, and lifetime for the counter-driven moving effect. */
typedef struct CyclingOffsetParticleBody {
    /* PAD: Bytes 0x00-0x01, 0x04-0x1B, 0x2C-0x5F keep the body layout. Nothing uses them after the node is cleared. */
    u8 pad_00[0x2];
    s16 frames_left;
    u8 pad_04[0x18];
    s16 phase_ticks;
    s16 phase;
    SpritePartTexture part;
    u8 pad_2C[0x34];
    s32 velocity_z;
} CyclingOffsetParticleBody;

extern s32 cycling_offset_particle_sprite_source[];
extern u8 projectile_impact_sprite_source[];
#endif
