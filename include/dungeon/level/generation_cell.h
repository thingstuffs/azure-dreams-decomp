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

#endif
