#include "script_symbols.h"
#include "shared/dungeon_item_entries.h"
#include "common.h"
#include "shared/game_work.h"
#include "engine/runtime.h"
#include "dungeon/effect/sprite.h"
#include "dungeon/level/generation_cell.h"
#include "dungeon/level/map_cell_flags.h"
#include "script_symbols.h"
#include "shared/item_ids.h"

/* If F_end_ending is set, unblock the 3 x 3 tiles in the middle of the map and return 1; else empty the first ground
 * item and return 0. */
s32 unblock_center_or_clear_first_item(void) {
    const s32 row_before = 31;
    const s32 row_center = 32;
    const s32 row_after = 33;
    MapGrid *grid_state;
    DungeonGenerationCell *cells;

    grid_state = &g_game_work.map;
    cells = grid_state->cells;
    if (test_resident_bit(F_end_ending) != 0) {
        cells[(row_before << grid_state->shiftX) + 31].flags &= ~TILE_BLOCKED;
        cells[(row_before << grid_state->shiftX) + 32].flags &= ~TILE_BLOCKED;
        cells[(row_before << grid_state->shiftX) + 33].flags &= ~TILE_BLOCKED;
        cells[(row_center << grid_state->shiftX) + 31].flags &= ~TILE_BLOCKED;
        cells[(row_center << grid_state->shiftX) + 32].flags &= ~TILE_BLOCKED;
        cells[(row_center << grid_state->shiftX) + 33].flags &= ~TILE_BLOCKED;
        cells[(row_after << grid_state->shiftX) + 31].flags &= ~TILE_BLOCKED;
        cells[(row_after << grid_state->shiftX) + 32].flags &= ~TILE_BLOCKED;
        cells[(row_after << grid_state->shiftX) + 33].flags &= ~TILE_BLOCKED;
        return 1;
    }
    dungeon_ground_items->kind = ITEM_KIND_NONE;
    dungeon_ground_items->subtype = 0;
    return 0;
}
