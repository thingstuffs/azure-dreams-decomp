#ifndef SHARED_DUNGEON_SPRITE_DATA_H
#define SHARED_DUNGEON_SPRITE_DATA_H

#include "shared/sprite_source.h"

/* Sprite source table of eight-byte entries; select_record_entry_and_value picks one by its index. */
extern SpriteSourceEntry effect_sprite_sources[];
/* The same selector uses entry zero here; no table extent is claimed. */
extern SpriteSourceEntry secondary_sprite;

/* The entries of effect_sprite_sources that all users share. */
enum EffectSpriteEntry {
    EFFECT_SPRITE_DEFAULT = 0, /* Sparks, bursts and other effects start at the shared sprite table's default frame */
    /* Neabreath starts and restarts its animation at frame two and uses it for nearby particles */
    EFFECT_SPRITE_NEABREATH = 2,
};

#endif
