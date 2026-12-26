#include "script_symbols.h"
#include "shared/dungeon_item_entries.h"
#include "common.h"
#include "shared/game_work.h"
#include "engine/runtime.h"
#include "dungeon/effect/sprite.h"
#include "dungeon/level/generation_cell.h"
#include "dungeon/level/map_cell_flags.h"
#include "script_symbols.h"


/* Clear bit 15 in the 3x3 grid region when F_end_ending is set; otherwise reset the state bytes. */
s32 clear_center_tile_flags_when_enabled(void) {
    const s32 row_before = 0x1F;
    const s32 row_center = 0x20;
    const s32 row_after = 0x21;
    MapGrid *grid_state;
    DungeonGenerationCell *cells;

    grid_state = &g_game_work.map;
    cells = grid_state->cells;
    if (test_resident_bit(F_end_ending) != 0) {
        cells[(row_before << grid_state->shiftX) + 0x1F].flags &= ~TILE_BLOCKED;
        cells[(row_before << grid_state->shiftX) + 0x20].flags &= ~TILE_BLOCKED;
        cells[(row_before << grid_state->shiftX) + 0x21].flags &= ~TILE_BLOCKED;
        cells[(row_center << grid_state->shiftX) + 0x1F].flags &= ~TILE_BLOCKED;
        cells[(row_center << grid_state->shiftX) + 0x20].flags &= ~TILE_BLOCKED;
        cells[(row_center << grid_state->shiftX) + 0x21].flags &= ~TILE_BLOCKED;
        cells[(row_after << grid_state->shiftX) + 0x1F].flags &= ~TILE_BLOCKED;
        cells[(row_after << grid_state->shiftX) + 0x20].flags &= ~TILE_BLOCKED;
        cells[(row_after << grid_state->shiftX) + 0x21].flags &= ~TILE_BLOCKED;
        return 1;
    }
    dungeon_ground_items->kind = 0;
    dungeon_ground_items->subtype = 0;
    return 0;
}
