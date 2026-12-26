#ifndef DUNGEON_LEVEL_FLOOR_OBJECT_SPRITE_SOURCES_H
#define DUNGEON_LEVEL_FLOOR_OBJECT_SPRITE_SOURCES_H

#include "common.h"

/* The picture of each trap by its type, 20 words: 0 for none; with bit 31 set the list of an animation, and with 0x20000000
 * as well one that lies flat on the floor; without bit 31 the address of a part, whose OR with 0x80000000 only restores
 * the upper bits. The address without them reaches the same memory. */
extern s32 floor_object_sprite_sources[];

#endif
