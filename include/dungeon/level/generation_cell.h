#ifndef DUNGEON_LEVEL_GENERATION_CELL_H
#define DUNGEON_LEVEL_GENERATION_CELL_H

#include "common.h"

/* Floor generation clears the grid, then the layout loader and corridor
 * builder set the tile kind, surface value and occupancy flags. */
typedef struct DungeonGenerationCell {
    u16 kind;
    s16 height;
    u16 flags;
} DungeonGenerationCell;

extern DungeonGenerationCell generation_cells[4096];

/* DungeonGenerationCell.flags while the floor is generated: in rooms a height step from 0 to FLOOR_STEP_TOP, in
 * corridors 1 (nonzero also says that the cell is taken); the border cells add 0x8001, and these marks for the search
 * of the ways through a room. Later enum TileFlags. */
enum GenerationCellMark {
    GENERATION_VISITED = 0x100,
    GENERATION_SEEN = 0x200, /* beside a visited cell and open to it */
};
#define FLOOR_STEP_TOP 9
#define FLOOR_STEP_COUNT 10
#define FLOOR_STEP_HEIGHT 0x20
#define HOLE_DEPTH 0x60
#define CELL_HEIGHT_BORDER 0x400 /* cells along the edge of the map */
#define CELL_HEIGHT_FILLED 0x4000 /* cells that no room and no corridor took */

/* DungeonGenerationCell.kind. */
enum GenerationCellKind {
    CELL_KIND_ELEVATOR = 1, /* cell with the elevator */
    CELL_KIND_BLOCK = 3, /* solid block: the edge of the map and the block that rises from the floor; not shown on the map screen */
    CELL_KIND_ROOM_TOP_RIGHT = 0xB, /* border of a room as written by write_rectangular_border (top = smaller y) */
    CELL_KIND_ROOM_BOTTOM_RIGHT = 0xC, /* border of a room as written by write_rectangular_border (top = smaller y) */
    CELL_KIND_ROOM_BOTTOM_LEFT = 0xD, /* border of a room as written by write_rectangular_border (top = smaller y) */
    CELL_KIND_ROOM_TOP_LEFT = 0xE, /* border of a room as written by write_rectangular_border (top = smaller y) */
    CELL_KIND_ROOM_EDGE_RIGHT = 0xF, /* border of a room as written by write_rectangular_border (top = smaller y) */
    CELL_KIND_ROOM_EDGE_BOTTOM = 0x10, /* border of a room as written by write_rectangular_border (top = smaller y) */
    CELL_KIND_ROOM_EDGE_LEFT = 0x11, /* border of a room as written by write_rectangular_border (top = smaller y) */
    CELL_KIND_ROOM_EDGE_TOP = 0x12, /* border of a room as written by write_rectangular_border (top = smaller y) */
    CELL_KIND_FLOOR = 0x13, /* plus the height step */
    CELL_KIND_FLOOR_LAST = 0x1C,
    CELL_KIND_FLOOR_ALTERNATE = 0x1D, /* every second floor tile, plus the height step */
    CELL_KIND_FLOOR_EXIT = 0x27, /* floor in front of a way out: ten kinds for each of the four sides */
    CELL_KIND_EDGE_EXIT = 0x4F, /* the way out through the edge: five kinds for each of the four sides, two steps each */
    CELL_KIND_HOLE = 0x63, /* plus half the height step */
    CELL_KIND_HOLE_LAST = 0x67,
    CELL_KIND_CORRIDOR = 0x68, /* corridor cell dug by the corridor builder */
};

#endif
