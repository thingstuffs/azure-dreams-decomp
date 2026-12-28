#ifndef DUNGEON_EFFECT_MESH_WAVE_SPRITE_SOURCES_H
#define DUNGEON_EFFECT_MESH_WAVE_SPRITE_SOURCES_H
#include "shared/sprite_part_command.h"

#include "dungeon/effect/spell_effect.h"
#include "modules/dungeon_ovl_1918800.h"

/* The wave controller owns the current projectile timer and the tile one step ahead of the caster (set for a shot at a
 * target). */
typedef struct ProjectileSelf {
    SpellEffectHeader effect;
    u8 pad_0C[0x6C];
    s16 target_z;
    u8 flags;
    s8 frames_left;
    u8 pad_7C[0x2];
    s16 direction;
    u8 pad_80[0x2];
    s16 timer;
    u8 pad_84[0x4];
    s16 frames_copy;
    s16 frames_squared;
    u8 pad_8C[0x4];
    s16 shrinking;
    s16 pulse_ticks;
    s16 pulse_period;
    u16 pulse_step;
    u8 pad_98[0x4];
    s16 timed_wave_done;
    u8 pad_9E[0x4];
    SpritePartTexture sprite_part;
    u8 pad_AE[0xC];
    u8 tile_x;
    u8 tile_y;
} ProjectileSelf;

extern SpritePartTexture wave_target_hit_sprite_source;
extern SpritePartTexture wave_projectile_impact_sprite_source;
extern SpritePartTexture wave_target_flash_sprite_source;
extern SpritePartTexture wave_projectile_sprite_source;

#endif
