#ifndef DUNGEON_LEVEL_GENERATION_CELL_H
#define DUNGEON_LEVEL_GENERATION_CELL_H

#include "common.h"

/* Floor generation clears the grid, then the layout loader and corridor
 * builder set the tile kind, surface value and occupancy flags. */
typedef struct DungeonGenerationCell {
    u16 kind;
    s16 value;
    u16 flags;
} DungeonGenerationCell;

extern DungeonGenerationCell generation_cells[4096];

/* DungeonGenerationCell.kind. */
enum GenerationCellKind {
    CELL_KIND_ELEVATOR = 1, /* cell with the elevator */
    CELL_KIND_ROOM_TOP_RIGHT = 0xB, /* border of a room as written by write_rectangular_border (top = smaller y) */
    CELL_KIND_ROOM_BOTTOM_RIGHT = 0xC, /* border of a room as written by write_rectangular_border (top = smaller y) */
    CELL_KIND_ROOM_BOTTOM_LEFT = 0xD, /* border of a room as written by write_rectangular_border (top = smaller y) */
    CELL_KIND_ROOM_TOP_LEFT = 0xE, /* border of a room as written by write_rectangular_border (top = smaller y) */
    CELL_KIND_ROOM_EDGE_RIGHT = 0xF, /* border of a room as written by write_rectangular_border (top = smaller y) */
    CELL_KIND_ROOM_EDGE_BOTTOM = 0x10, /* border of a room as written by write_rectangular_border (top = smaller y) */
    CELL_KIND_ROOM_EDGE_LEFT = 0x11, /* border of a room as written by write_rectangular_border (top = smaller y) */
    CELL_KIND_ROOM_EDGE_TOP = 0x12, /* border of a room as written by write_rectangular_border (top = smaller y) */
    CELL_KIND_CORRIDOR = 0x68, /* corridor cell dug by the corridor builder */
};

#endif
