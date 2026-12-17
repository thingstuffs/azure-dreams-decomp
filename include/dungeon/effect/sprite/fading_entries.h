#ifndef DUNGEON_EFFECT_SPRITE_FADING_ENTRIES_H
#define DUNGEON_EFFECT_SPRITE_FADING_ENTRIES_H

#include "common.h"
#include "shared/sprite_source.h"

/* Dungeon resident sprite source table at 0x800DECF8: eight-byte source entries. */
extern SpriteSourceEntry fading_sprite_entries[];


extern SpriteSourceEntry expand_fade_sprite_source[];

extern u8 uboat_aura_cancel_frames[];

#endif
