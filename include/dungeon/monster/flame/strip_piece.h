#ifndef DUNGEON_MONSTER_FLAME_STRIP_PIECE_H
#define DUNGEON_MONSTER_FLAME_STRIP_PIECE_H

#include "common.h"
#include "shared/sprite_frame_state.h"
#include "shared/sprite_part_command.h"

/* Both the Flame and Nyuel strip constructors install tick_effect_lifetime.
 * Each strip owns four corner colors and a copied sprite source. */
typedef struct FlameStripPiece {
    u8 pad_00[4];
    SpriteColor colors[4];
    u8 pad_14[6];
    s16 remaining_ticks;
    s16 unk_1C;
    u8 pad_1E[0xA];
    SpritePartTexture texture_entry;
    u8 pad_34[0x30];
    s16 vertices[4][3];
} FlameStripPiece;
void tick_effect_lifetime(FlameStripPiece *piece);

/* Body of a segment of the ring of fire and of the 16 segments of Nyuel's cylinder: its tint, the fade timer and the four
 * corners that the textured strips take; in every tick a segment makes four of them, one above the other. */
typedef struct RingSegmentBody {
    u8 pad_00[4];
    u8 red;
    u8 green;
    u8 blue;
    u8 pad_07[0xF];
    s16 phase;
    u8 pad_18[2];
    s16 remaining_ticks;
    u16 source_action_timer;
    s16 texture_offset;
    u16 texture_tick;
    u8 pad_22[0x42];
    s16 vertices[4][3];
} RingSegmentBody;

#endif
