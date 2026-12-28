#ifndef SHARED_DUNGEON_SPRITE_DATA_H
#define SHARED_DUNGEON_SPRITE_DATA_H

#include "shared/sprite_source.h"

/* Sprite source table of eight-byte entries; select_record_entry_and_value picks one by its index. */
extern SpriteSourceEntry effect_sprite_sources[];
/* The same selector uses entry zero here; no table extent is claimed. */
extern SpriteSourceEntry secondary_sprite;

#endif
