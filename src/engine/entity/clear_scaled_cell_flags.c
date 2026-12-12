#include "common.h"
#include "shared/game_work.h"
#include "dungeon/level/generation_cell.h"
#include "engine/entity.h"

/* Clear the two pairs of boundary tiles in each of rows 10 and 11. */
void clear_scripted_boundary_cells(void)
{
    MapGrid *table = &g_game_work.map;
    DungeonGenerationCell *cells = table->cells;
    s32 index;

    for (index = 10; index < 12; index++) {
        cells[(index << table->shiftX) + 20].flags &= 0x7FFF;
        cells[(index << table->shiftX) + 21].flags &= 0x7FFF;
        cells[(index << table->shiftX) + 42].flags &= 0x7FFF;
        cells[(index << table->shiftX) + 43].flags &= 0x7FFF;
    }
}
