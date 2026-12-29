#ifndef TOWN_MINIGAME_POOL_PALETTE_DATA_H
#define TOWN_MINIGAME_POOL_PALETTE_DATA_H

#include "common.h"
#include "shared/sprite_part_command.h"
#include "engine/texture/sprite_part_list.h"

/* Sixteen pool CLUT colors at 0x80113138; the next object starts at 0x80113158. */
extern u16 pool_palette_backup[PALETTE_COLORS];

void pool_clut_store(void);

extern SpritePartCommand pool_clean_effect_sprite_source[];

#endif
