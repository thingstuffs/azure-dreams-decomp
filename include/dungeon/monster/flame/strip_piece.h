#ifndef DUNGEON_MONSTER_FLAME_STRIP_PIECE_H
#define DUNGEON_MONSTER_FLAME_STRIP_PIECE_H

#include "common.h"
#include "shared/sprite_frame_state.h"

/* Both the Flame and Nyuel strip constructors install tick_effect_lifetime.
 * Each strip owns four corner colors and a copied sprite source. */
typedef struct FlameStripPiece {
    u8 pad_00[4];
    SpriteColor colors[4];
    u8 pad_14[6];
    s16 remaining_ticks;
    s16 unk_1C;
    u8 pad_1E[0xA];
    u8 texture_entry[12];
    u8 pad_34[0x30];
    s16 vertices[4][3];
} FlameStripPiece;

#endif
