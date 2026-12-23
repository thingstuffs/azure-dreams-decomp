#include "common.h"
#include "shared/game_work.h"
#include "dungeon/level/generation_cell.h"
#include "engine/entity.h"
#include "dungeon/level/map_cell_flags.h"

/* Clear the two pairs of boundary tiles in each of rows 10 and 11. */
void clear_scripted_boundary_cells(void)
{
    MapGrid *table = &g_game_work.map;
    DungeonGenerationCell *cells = table->cells;
    s32 index;

    for (index = 10; index < 12; index++) {
        cells[(index << table->shiftX) + 20].flags &= ~TILE_BLOCKED;
        cells[(index << table->shiftX) + 21].flags &= ~TILE_BLOCKED;
        cells[(index << table->shiftX) + 42].flags &= ~TILE_BLOCKED;
        cells[(index << table->shiftX) + 43].flags &= ~TILE_BLOCKED;
    }
}
