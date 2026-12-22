#include "shared/dungeon_item_entries.h"
#include "common.h"
#include "shared/game_work.h"
#include "engine/runtime.h"
#include "dungeon/effect/sprite.h"
#include "dungeon/level/generation_cell.h"


/* Clear bit 15 in the 3x3 grid region when flag 0xA2 is set; otherwise reset the state bytes. */
s32 clear_center_tile_flags_when_enabled(void) {
    const s32 row_before = 0x1F;
    const s32 row_center = 0x20;
    const s32 row_after = 0x21;
    MapGrid *grid_state;
    DungeonGenerationCell *cells;
    s32 result;

    grid_state = &g_game_work.map;
    cells = grid_state->cells;
    if (test_resident_bit(0xA2) != 0) {
        cells[(row_before << grid_state->shiftX) + 0x1F].flags &= 0x7FFF;
        cells[(row_before << grid_state->shiftX) + 0x20].flags &= 0x7FFF;
        cells[(row_before << grid_state->shiftX) + 0x21].flags &= 0x7FFF;
        cells[(row_center << grid_state->shiftX) + 0x1F].flags &= 0x7FFF;
        cells[(row_center << grid_state->shiftX) + 0x20].flags &= 0x7FFF;
        cells[(row_center << grid_state->shiftX) + 0x21].flags &= 0x7FFF;
        cells[(row_after << grid_state->shiftX) + 0x1F].flags &= 0x7FFF;
        cells[(row_after << grid_state->shiftX) + 0x20].flags &= 0x7FFF;
        cells[(row_after << grid_state->shiftX) + 0x21].flags &= 0x7FFF;
        return 1;
    }
    result = 0;
    dungeon_ground_items->kind = 0;
    dungeon_ground_items->subtype = 0;
    return result;
}
