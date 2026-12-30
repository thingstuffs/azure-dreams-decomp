#ifndef DUNGEON_SPELL_ICE_FINGER_H
#define DUNGEON_SPELL_ICE_FINGER_H
struct ObjectPosition;
#include "common.h"
#include "dungeon/effect/spell_effect.h"
#include "shared/object_node.h"
#include "shared/dungeon_effect_views.h"
#include "shared/sprite_frame_state.h"
#include "shared/sprite_part_command.h"
#include "shared/vector.h"
#include "dungeon/effect/sprite/unaligned_direction_steps.h"
#include "dungeon/effect/particle.h"

/* Motion and lifetime fields shared by lingering terrain-colliding sprites. */
typedef struct LingeringBallisticSpriteBody {
    /* PAD: Bytes 0x00-0x2B, 0x2E-0x8B keep the body layout. Nothing uses them after the node is cleared. */
    u8 pad_00[0x2C];
    s16 ticks_left;
    u8 pad_2E[0x5E];
    s32 velocity_x;
    s32 velocity_y;
    s32 velocity_z;
    s32 accel_x;
    s32 accel_y;
    s32 accel_z;
} LingeringBallisticSpriteBody;

/* The timed rectangle holds its own sprite command. The blue player afterimage spawner also keeps the source spell
 * and tracks eight texture slots here. */
typedef struct StagedRectangleSpriteBody {
    u8 pad_00[0x2C];
    s16 ticks_left;
    u8 pad_2E[0x0A];
    SpritePartTexture part; /* the sprite's one part command (the sprite source points here) */
    u8 pad_44[0x20];
    s16 occupied_slots[AFTERIMAGE_SLOT_COUNT];
    u8 pad_74[8];
    struct StagedParticleSpell *source;
} StagedRectangleSpriteBody;

/* Shared motion, lifetime, and packed sprite data for the staged projectiles. */
typedef struct StagedParticleEffectBody {
    u8 pad_00[0x2C];
    s16 ticks_left;
    u16 initial_ticks;
    u8 pad_30[4];
    s16 frame_ticks;
    u8 pad_36[2];
    SpritePartTexture part;
    u8 pad_44[0xC];
    s16 elapsed_ticks; /* animation frame of the expanding sprite; the shrinking projectiles count their updates here */
    u8 pad_52[0x3A];
    s32 velocity_x;
    s32 velocity_y;
    s32 velocity_z;
    s32 accel_x;
    s32 accel_y;
    s32 accel_z;
} StagedParticleEffectBody;

/* Promoted Layer-2 record names and layouts are shared without changing the bodies. */

#include "shared/tile_object.h"
#include "shared/slus_callbacks.h"
#include "sdk/rand.h"
#include "dungeon/effect/particle/display_copy_records.h"
typedef struct TimedRectangleChildBody {
    /* PAD: The 106 padding bytes preserve body offsets. Source and traces show no use after the node clear. */
    u8 pad_00[0x2C];
    s16 ticks_left;
    s16 total_ticks;
    u8 pad_30[0x8];
    SpritePartTexture part; /* the sprite's one part command (the sprite source points here); its texture corner is
                             * that of the slot's rectangle, 0x40 less in X */
    u8 pad_44[0xC];
    s16 slot_index;
    u8 pad_52[0x2A];
    StagedRectangleSpriteBody *owner;
} TimedRectangleChildBody;
typedef struct {
    SignedPair16 steps[8];
} StagedParticleDirectionTable;
typedef struct StagedParticleSpell {
    SpellEffectHeader spell;
    s16 x;
    s16 y;
    s16 z;
    s16 old_x;
    s16 old_y;
    s16 old_z;
    s16 mid_x;
    s16 mid_y;
    s16 mid_z;
    u8 pad1E[2];
    s16 timer;
    u8 pad22[4];
    s16 table_index;
    u8 pad28[4];
    u16 counter;
} StagedParticleSpell;
extern const StagedParticleDirectionTable target_effect_direction_steps;
extern const RectTable target_particle_texture_rects;
extern s16 particle_activity;
extern PackedVec3 staged_particle_sprite_data;
void create_lingering_ballistic_sprite(StagedParticleSpell *spell, ObjectPosition *unused_position,
                                       struct SpriteFrameState *unused_sprite, s16 offset_x, s16 offset_y,
                                       s16 offset_z);
void shrink_effect_and_step_texture(StagedParticleEffectBody *effect, ObjectPosition *position,
                                    SpriteFrameState *sprite);
void update_particle_emitting_projectile(StagedParticleEffectBody *body, struct ObjectPosition *position,
                                         struct SpriteFrameState *sprite);
void expand_and_animate_sprite_effect(StagedParticleEffectBody *effect, ObjectPosition *position,
                                      SpriteFrameState *sprite);
void fade_out_point(PointRecord *point);
void update_terrain_colliding_sprite(LingeringBallisticSpriteBody *motion, ObjectPosition *position,
                                     SpriteFrameState *sprite);
void create_blue_player_afterimage_spawner(StagedParticleSpell *spell, ObjectPosition *unused_position,
                                           struct SpriteFrameState *unused_sprite);
void spawn_blue_player_afterimage(StagedRectangleSpriteBody *owner);
void update_ice_finger_spell(StagedParticleSpell *spell, ObjectPosition *position, struct SpriteFrameState *sprite);
void create_brief_ballistic_sprite(StagedParticleSpell *spell, ObjectPosition *unused_position,
                                   struct SpriteFrameState *unused_sprite, s16 x, s16 y, s16 z);
void shrink_particle_emitting_projectile(StagedParticleEffectBody *effect, struct ObjectPosition *position,
                                         SpriteFrameState *sprite);
void fade_staged_rectangle_sprite(StagedRectangleSpriteBody *effect, s32 unused, SpriteFrameState *sprite);
void fade_sprite_toward_blue(TimedRectangleChildBody *body, ObjectPosition *unused_position, SpriteFrameState *sprite);
void spawn_jittered_point_child(ObjectNodeHeader *parent, s32 direction, s32 color, s32 brightness, s16 x_offset,
                                s16 y_offset, s16 z_offset);
#include "dungeon/effect/particle.h"
void create_randomized_paletted_sprite(void *unused_owner, ObjectPosition *unused_position,
                                       struct SpriteFrameState *unused_sprite, s16 x, s16 y, s16 z);

/* Collision state, countdown, and motion for a randomized paletted sprite. */
typedef struct RandomizedPalettedSpriteBody {
    /* PAD: Bytes 0x00-0x29, 0x30-0x33, 0x36-0x8B keep the body layout. Nothing uses them after the node is cleared. */
    u8 pad_00[0x2A];
    s16 bounced;
    s16 remaining_ticks;
    s16 initial_ticks;
    u8 pad_30[0x4];
    s16 animation_ticks;
    u8 pad_36[0x56];
    s32 velocity_x;
    s32 velocity_y;
    s32 velocity_z;
    s32 accel_x;
    s32 accel_y;
    s32 accel_z;
} RandomizedPalettedSpriteBody;

void update_colliding_particle_sprite(RandomizedPalettedSpriteBody *effect, ObjectPosition *position,
                                      SpriteFrameState *sprite);

extern SpritePartTexture staged_particle_small_sprite_source;
extern SpritePartTexture staged_particle_square_sprite_source;
extern SpritePartTexture staged_particle_wide_sprite_source;

#endif
