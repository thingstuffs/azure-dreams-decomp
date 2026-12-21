#ifndef SHARED_DUNGEON_PARTICLE_TEMPLATE_H
#define SHARED_DUNGEON_PARTICLE_TEMPLATE_H
#include "shared/sprite_part_command.h"

/* Twelve bytes are copied into particle +0x56. This is the observed
 * read span; the allocation beyond it is not established. */
extern SpritePartTexture particle_sprite_template;

#endif
