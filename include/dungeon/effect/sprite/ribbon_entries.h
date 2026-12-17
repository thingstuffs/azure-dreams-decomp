#ifndef DUNGEON_EFFECT_SPRITE_RIBBON_ENTRIES_H
#define DUNGEON_EFFECT_SPRITE_RIBBON_ENTRIES_H

#include "common.h"

extern u8 ribbon_sprite_entries[];
extern s16 eight_part_ribbon_direction_offsets[8][2];

typedef struct {
    s16 values[8][3][3];
} LocalPositionTable;

extern LocalPositionTable ribbon_trail_start_offsets;
extern u8 ribbon_texture_command[];

#endif
