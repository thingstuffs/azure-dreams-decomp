#ifndef SHARED_SCRATCHPAD_H
#define SHARED_SCRATCHPAD_H
#include "common.h"
#include "engine/graphics/sprite_scratch.h"
/* Layouts placed in the PS1 1 KB scratchpad RAM at 0x1F800000; the base remains explicit at each caller. */

/* Corner angles and the gaps between consecutive angles, taken around the full turn and tested against half a turn. */
typedef struct ScratchQuadTurnOutput {
    /* 0x000 */ s32 angles[4]; /* ratan2 results; slots 1 to 3 are overwritten with deltas */
    /* 0x010 */ u8 pad_10[4];
    /* 0x014 */ s32 gaps[3];
} ScratchQuadTurnOutput;

/* Coordinates, height bounds and cell position for one terrain surface query. */
typedef struct TerrainQueryFields {
    /* 0x000 */ s16 query_x; /* query X within the tile */
    /* 0x002 */ s16 query_y; /* query Y within the tile */
    /* 0x004 */ s32 candidate_height;
    /* 0x008 */ s32 best_height; /* first the clamped tile row; then the smallest qualifying z, from 0x400 on */
    /* 0x00C */ s32 limit; /* minimum accepted height */
    /* 0x010 */ s16 cell_index; /* linear map cell index */
    /* 0x012 */ s16 face_offset; /* negated cell height offset */
} TerrainQueryFields;

/* TerrainQueryFields.best_height starts at the missing-floor value and only accepts upward faces. */
enum TerrainQueryLimit {
    TERRAIN_NO_SURFACE = 0x400, /* Height that stands for no surface; it lies below every floor */
    /* Accept floor faces whose normal Z is strictly below the negative of this limit */
    TERRAIN_FLOOR_NORMAL_Z_LIMIT = 0x7FF,
};

/* Packed pair of tile-local corner coordinates in terrain-query scratch storage.
 * sample_terrain_surface_height fills it from a vertex and subtracts the query position. */
/* UNION: sample_terrain_surface_height copies each vertex word into its scratchpad pair and subtracts the query
 * coordinates from the two halves. is_point_in_quad tests the whole word for zero and takes the angle of a corner from
 * the halves. */
typedef union {
    u32 word; /* packed X/Y halfwords copied from the vertex */
    struct {
        s16 x; /* corner X relative to the query point, in world units */
        s16 y; /* corner Y relative to the query point, in world units */
    } half;
} TerrainQueryCorner;

/* Scratchpad work for one terrain-height query, filled by sample_terrain_surface_height.
 * A sprite or mesh drawer that asks for a height keeps its own work, position and angles included, in front of the
 * query, so the query starts behind it. */
typedef struct TerrainQueryScratch {
    SpriteQuadScratch drawer; /* the caller's, left alone by the query */
    TerrainQueryFields query;
    TerrainQueryCorner p0; /* first corner relative to the query point */
    TerrainQueryCorner p1; /* second corner relative to the query point */
    TerrainQueryCorner p2; /* third corner relative to the query point */
    TerrainQueryCorner p3; /* fourth corner relative to the query point */
    ScratchQuadTurnOutput turn;
} TerrainQueryScratch;

/* The corners of the flame in ParticleFlameScratch. */
enum FlameGeometry {
    FLAME_CORNER_COUNT = 4, /* The flame and its glow are quads: four corners, colors and projected points */
};

/* Work of draw_particle_emitter_quads, the flame drawer: the corners, their colors and the projected points. */
typedef struct ParticleFlameScratch {
    SVECTOR corners[FLAME_CORNER_COUNT];
    u8 pad_20[0x20];
    SpriteColor colors[FLAME_CORNER_COUNT];
    u8 pad_50[0x30];
    s32 screen[FLAME_CORNER_COUNT];
} ParticleFlameScratch;

/* Work of build_filtered_catalog_glyph: the font bitmap with an empty border, the copy in which the pixels
 * of thin strokes are raised from 1 to 2, and the output words of a row reduced from sixteen pixels to twelve. */
typedef struct FilteredGlyphScratch {
    u8 *grid_cursor;
    u8 *cell_cursor;
    u16 *cell_words; /* the cells read two bytes at a time */
    u16 *source; /* the character's rows in the font */
    s16 *out;
    u8 pixels[8]; /* pixel pairs of a font row; later the four pixels of a word */
    u8 pad_1C[0x18];
    u8 grid[180]; /* ten bytes in a row: one border byte on either side of eight pixel pairs */
    /* UNION: build_filtered_catalog_glyph thickens the cell pixel pair by pixel pair and then reads each row in
     * halfwords. Eight pairs in a row, without the border. */
    union {
        u8 pairs[128];
        u16 words[64];
    } cell;
    u16 out_words[3];
    u16 pad_16E;
    u16 word;
    u16 first_neighbor; /* bit numbers in neighbor_mask, when exactly two are set */
    u16 second_neighbor;
    u8 neighbor_mask; /* the set pixels around this one, one bit each */
    u8 neighbor_count;
} FilteredGlyphScratch;

#endif
