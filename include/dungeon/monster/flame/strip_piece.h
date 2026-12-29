#ifndef DUNGEON_MONSTER_FLAME_STRIP_PIECE_H
#define DUNGEON_MONSTER_FLAME_STRIP_PIECE_H

#include "common.h"
#include "shared/sprite_frame_state.h"
#include "shared/sprite_part_command.h"

/* The second index of FlameStripPiece.vertices, and the size of the table. */
enum StripCoordinate {
    STRIP_COORD_X = 0, /* X of a corner */
    STRIP_COORD_Y = 1, /* Y of a corner */
    STRIP_COORD_Z = 2, /* Z of a corner */
    STRIP_COORD_COUNT = 3, /* The strip copies three coordinates for each of its four corners */
    STRIP_CORNER_COUNT = 4, /* Each strip copies four corners, each with three coordinates */
};

/* Both the Flame and Nyuel strip constructors install tick_effect_lifetime.
 * Each strip owns four corner colors and a copied sprite source. */
typedef struct FlameStripPiece {
    u8 pad_00[4];
    SpriteColor colors[STRIP_CORNER_COUNT];
    u8 pad_14[6];
    s16 remaining_ticks;
    s16 unk_1C;
    u8 pad_1E[0xA];
    SpritePartTexture texture_entry;
    u8 pad_34[0x30];
    s16 vertices[STRIP_CORNER_COUNT][STRIP_COORD_COUNT];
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
    s16 vertices[STRIP_CORNER_COUNT][STRIP_COORD_COUNT];
} RingSegmentBody;

/* RingSegmentBody.phase controls Flame and Nyuel strip brightness. */
enum RingSegmentPhase {
    RING_SEGMENT_FADE_IN = 0, /* Raise the strip colors from black as the first ten ticks elapse */
    RING_SEGMENT_HOLD = 1, /* Hold the color while Flame emits sparks and Nyuel waits */
    RING_SEGMENT_FADE_OUT = 2, /* Reduce brightness with the ticks left before removal */
};

/* Geometry and texture layout of the strips built from RingSegmentBody. */
enum RingStripLayout {
    RING_STRIP_TOP = 3, /* Blacken the top two corners of the uppermost strip */
    RING_STRIP_COLUMN_STRIDE = 4, /* Advance the texture origin by this many texels per column */
    RING_STRIP_COUNT = 4, /* Stack this many quads vertically on each segment */
    RING_STRIP_ROW_STRIDE = 8, /* Advance the texture origin by this many texels per animation row */
    RING_SEGMENT_COUNT = 16, /* Build a full ring of vertical segments around the actor */
};

#endif
