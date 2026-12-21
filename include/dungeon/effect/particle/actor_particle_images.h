#ifndef DUNGEON_EFFECT_PARTICLE_ACTOR_PARTICLE_IMAGES_H
#define DUNGEON_EFFECT_PARTICLE_ACTOR_PARTICLE_IMAGES_H
#include "shared/sprite_part_command.h"

#include "dungeon/effect/spell_effect.h"
#include "modules/dungeon_ovl_18f4800.h"

/* The particle spell keeps a private copy of the image and the target tile. */
typedef struct Actor33 {
    SpellEffectHeader spell;
    u8 pad0C[0x6C];
    s16 target_y;
    u8 flags7A;
    s8 countdown;
    u8 pad7C[2];
    s16 direction;
    u8 pad80[2];
    u16 timer82;
    s16 timer84;
    u8 pad86[2];
    s16 step88;
    s16 color_step;
    u16 accel;
    u8 pad8E[6];
    SpritePartTexture image_data;
    s8 target_x;
    s8 target_z;
} Actor33;

extern SpritePartTexture actor_particle_images;

#endif
