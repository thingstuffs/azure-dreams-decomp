#ifndef DUNGEON_EFFECT_PARTICLE_UPDATE_FLAG_H
#define DUNGEON_EFFECT_PARTICLE_UPDATE_FLAG_H

#include "common.h"
#include "shared/sprite_part_command.h"

extern s16 particle_update_flag;

/* The cleanup direction steps, one pair per facing; copied to the stack as one unaligned block. */
typedef struct { struct { s16 first; u16 second; } pair[8]; } __attribute__((packed)) Packed32;

extern Packed32 particle_cleanup_direction_steps;
extern SpritePartTexture particle_cleanup_tiled_fade_command;
extern SpritePartTexture particle_cleanup_still_child_command;
extern SpritePartTexture particle_cleanup_bobbing_child_command;
extern SpritePartTexture particle_cleanup_animated_child_command;
extern SpritePartTexture particle_cleanup_main_sprite_command;

#endif
