#ifndef MORE_FRAGMENT_B4F0C_H
#define MORE_FRAGMENT_B4F0C_H
#include "common.h"
#include "shared/dungeon_height_query.h"
#include "modules/dungeon_engine_tile_map_fragment_b5d50.h"
s32 clearance_word_coords(s32 direction, s32 x, s32 y, s16 height) __asm__("func_8009A540");
s32 terrain_height_words(s32 x, s32 y, s32 height) __asm__("func_800BCB04");
s16 terrain_height_short(s32 x, s32 y, s16 height) __asm__("func_800BCB04");
#endif
