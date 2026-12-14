#ifndef DUNGEON_EFFECT_SPRITE_FLASH_ENTRIES_H
#define DUNGEON_EFFECT_SPRITE_FLASH_ENTRIES_H

#include "shared/sprite_source.h"

extern SpriteSourceEntry flash_sprite_entries[];

struct ChannelTintedFlashBody;
struct ObjectPosition;
struct SpriteFrameState;

/* Linked copy of update_triple_flash_effect. */
void func_800248C0(struct ChannelTintedFlashBody *, struct ObjectPosition *, struct SpriteFrameState *);

#endif
