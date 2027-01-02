#ifndef DUNGEON_SPELL_DARK_WAVE_H
#define DUNGEON_SPELL_DARK_WAVE_H

#include "shared/entity.h"
#include "shared/object_node.h"
#include "shared/sprite_frame_state.h"
#include "shared/sprite_part_command.h"
#include "dungeon/effect/spell_effect.h"

/* Body of the spell that update_dark_wave_spell runs: its phase and direction, the flag that its projectile sets
 * when it is done, and the projectile with its position. */
typedef struct ResolvedItemEffect {
    /* PAD: Bytes 0x0C-0x7D, 0x80-0x83, 0x8A-0x9F, 0xA2-0xA7 keep the body layout.
     * Nothing uses them after the node is cleared. Observed from creation to removal. */
    SpellEffectHeader spell;
    u8 pad_0C[0x72];
    s16 direction;
    u8 pad_80[4];
    s16 frame;
    s16 complete;
    s16 follow_spawned;
    u8 pad_8A[0x16];
    s8 tile_x;
    s8 tile_y;
    u8 pad_A2[6];
    ObjectNodeHeader *spawned;
    struct ObjectPosition *motion;
} ResolvedItemEffect;

/* Directional sprite copy allocated by update_dark_wave_spell and advanced by its update slot. */
typedef struct ResolvedItemProjectile {
    u8 pad_00[0x56];
    s16 burst_scale;
    s16 phase;
    s16 phase_timer;
    s16 range;
    u8 pad_5E[2];
    s16 has_target;
    s16 impact_delay;
    u8 pad_64[6];
    u8 kind;
    u8 pad_6B;
    u16 direction;
    u8 pad_6E[4];
    u16 color_cycle;
    u8 pad_74[0x10];
    struct ActorRecord *owner;
    struct ActorRecord *target;
    ResolvedItemEffect *controller;
    s16 target_x;
    s16 target_y;
    s16 origin_x;
    s16 origin_y;
    s32 velocity_x;
    s32 velocity_y;
    s32 velocity_z;
} ResolvedItemProjectile;

/* Body of the grey sprite that create_positioned_render_effect places at the projectile's impact:
 * it sets both counts to 60 and keeps the projectile's target, and installs
 * spin_scale_and_flicker_sprite, which counts ticks_left down to removal. */
typedef struct PositionedRenderEffectBody {
    /* PAD: Bytes 0x00-0x59, 0x5E-0x75, 0x82-0x87 keep the body layout.
     * Nothing uses them after the node is cleared. Observed from creation to removal. */
    u8 pad_00[0x5A];
    s16 ticks_left;
    s16 tick_total;
    u8 pad_5E[0x18];
    SpritePartTexture part; /* the sprite's one part command (the sprite source points here) */
    u8 pad_82[0x6];
    struct ActorRecord *target;
} PositionedRenderEffectBody;

/* Body of the sprite effect that grows and fades: create_random_offset_effect sets the two counts and
 * installs grow_and_fade_trail_sprite. */
typedef struct FadingSpriteEffectBody {
    /* PAD: Bytes 0x00-0x59 keep the body layout.
     * Nothing uses them after the node is cleared. Observed from creation to removal. */
    u8 pad_00[0x5A];
    s16 ticks_left;
    s16 tick_total;
} FadingSpriteEffectBody;

/* One radial spark, shared by the fade update and the linked quad renderer. */
typedef struct RadialSparkBody {
    SpriteColor colors[4];
    SpriteColor original[4];
    s16 vertices[4][3];
    u8 pad_38[0x22];
    s16 remaining;
    s16 duration;
} RadialSparkBody;

extern SpritePartTexture positioned_effect_sprite_commands_template;

void update_dark_wave_spell(ResolvedItemEffect *effect_state, ObjectPosition *position, SpriteFrameState *sprite);

#endif
