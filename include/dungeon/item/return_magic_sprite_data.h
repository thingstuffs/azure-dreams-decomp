#ifndef DUNGEON_ITEM_RETURN_MAGIC_SPRITE_DATA_H
#define DUNGEON_ITEM_RETURN_MAGIC_SPRITE_DATA_H

#include "common.h"

struct ObjectNodeHeader;
struct ActorRecord;
extern struct ActorRecord *return_magic_effect_object;
extern struct ObjectNodeHeader *return_magic_fade_object;

/* Sprite source installed by the return magic actor effects. */
extern u8 return_magic_sprite_data[];

#endif
