#ifndef DUNGEON_LEVEL_GENERATION_CELL_H
#define DUNGEON_LEVEL_GENERATION_CELL_H

#include "common.h"

/* One cell of a floor, in MapGrid.cells. Floor generation clears the grid, then the layout loader and the corridor
 * builder set the members; the height queries and the meshes of the floor read them while it is played. */
typedef struct DungeonGenerationCell {
    u16 kind; /* what the cell is; also the index into MapGrid.cell_faces */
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
#define FLOOR_STEP_BOTTOM 0 /* The floor cannot be lowered any further once its step reaches zero */
/* Room interiors start at base height minus 128 before random patches raise or lower them */
#define FLOOR_STEP_INITIAL 6
#define FLOOR_STEP_TOP 9
#define FLOOR_STEP_COUNT 10
#define FLOOR_STEP_HEIGHT 32
#define PILLAR_BASE_DEPTH 96 /* the model of a pillar starts this far below the floor and ends as far above it */
#define CELL_HEIGHT_BORDER 1024 /* cells along the edge of the map */
#define CELL_HEIGHT_FILLED 0x4000 /* cells that no room and no corridor took */

/* DungeonGenerationCell.kind. */
enum GenerationCellKind {
    CELL_KIND_EMPTY = 0, /* The cell has no tile to draw or surface to sample */
    CELL_KIND_ELEVATOR = 1, /* cell with the elevator */
    CELL_KIND_BLOCK = 3, /* solid block: the edge of the map and the block that rises from the floor; not shown on the map screen */
    CELL_KIND_ROOM_TOP_RIGHT = 0xB, /* border of a room as written by write_rectangular_border (top = smaller y) */
    CELL_KIND_ROOM_BOTTOM_RIGHT = 0xC,
    CELL_KIND_ROOM_BOTTOM_LEFT = 0xD,
    CELL_KIND_ROOM_TOP_LEFT = 0xE,
    CELL_KIND_ROOM_EDGE_RIGHT = 0xF,
    CELL_KIND_ROOM_EDGE_BOTTOM = 0x10,
    CELL_KIND_ROOM_EDGE_LEFT = 0x11,
    CELL_KIND_ROOM_EDGE_TOP = 0x12,
    CELL_KIND_FLOOR = 0x13, /* plus the height step */
    CELL_KIND_FLOOR_LAST = 0x1C,
    CELL_KIND_FLOOR_ALTERNATE = 0x1D, /* every second floor tile, plus the height step */
    CELL_KIND_FLOOR_EXIT = 0x27, /* floor in front of a way out: ten kinds for each of the four sides */
    CELL_KIND_EDGE_EXIT = 0x4F, /* the way out through the edge: five kinds for each of the four sides, two steps each */
    CELL_KIND_PILLAR = 0x63, /* floor with a pillar, plus half the height step */
    CELL_KIND_PILLAR_LAST = 0x67,
    CELL_KIND_CORRIDOR = 0x68, /* The first pass marks the corridor with flags set to 1. The second sets its height. */
    CELL_KIND_DECOR_A = 0x6B, /* Begin decorated floor range A for the large-amount hook */
    CELL_KIND_DECOR_A_LAST = 0x6F, /* End decorated floor range A for the large-amount hook */
    CELL_KIND_DECOR_B = 0x70, /* Begin decorated floor range B for the large-amount hook */
    CELL_KIND_DECOR_B_LAST = 0x74, /* End decorated floor range B for the large-amount hook */
    CELL_KIND_DECOR_C = 0x75, /* Begin decorated floor range C for the large-amount hook */
    CELL_KIND_DECOR_C_LAST = 0x79, /* End decorated floor range C for the large-amount hook */
    CELL_KIND_DECOR_D = 0x7A, /* Begin decorated floor range D for the large-amount hook */
    CELL_KIND_DECOR_D_LAST = 0x7E, /* End decorated floor range D for the large-amount hook */
};

/* Side length in cells of the full dungeon generation grid. */
#define GENERATION_GRID_SIDE 64 /* Cells along one side of the floor grid */

#endif
