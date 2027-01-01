#ifndef DUNGEON_EFFECT_PARTICLE_ACTOR_PARTICLE_IMAGES_H
#define DUNGEON_EFFECT_PARTICLE_ACTOR_PARTICLE_IMAGES_H
#include "shared/sprite_part_command.h"

#include "dungeon/effect/spell_effect.h"
#include "dungeon/spell/loblind.h"

/* The particle spell keeps a private copy of the image and the tile one step ahead of the caster. */
typedef struct LoBlindSpell {
    SpellEffectHeader spell;
    u8 pad0C[0x6C];
    s16 target_z;
    u8 draw_flags;
    s8 countdown;
    u8 pad7C[2];
    s16 direction;
    u8 pad80[2];
    u16 finish_timer;
    s16 impact_timer;
    u8 pad86[2];
    s16 scale_decrement;
    s16 color_step;
    u16 angular_velocity;
    u8 pad8E[6];
    SpritePartTexture sprite_part;
    s8 next_tile_x;
    s8 next_tile_y;
} LoBlindSpell;

extern SpritePartTexture actor_particle_images;

#endif
