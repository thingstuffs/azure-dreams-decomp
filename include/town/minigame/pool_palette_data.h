#ifndef TOWN_MINIGAME_POOL_PALETTE_DATA_H
#define TOWN_MINIGAME_POOL_PALETTE_DATA_H

#include "common.h"
#include "shared/sprite_part_command.h"

/* Sixteen pool CLUT colors at 0x80113138; the next object starts at 0x80113158. */
extern u16 pool_palette_backup[16];

void pool_clut_store(s32 unused_0);

extern SpritePartCommand pool_clean_effect_sprite_source[];

#endif
