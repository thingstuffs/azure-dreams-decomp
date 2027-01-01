#include "common.h"
#include "dungeon/effect/mesh/generation_tile_bytes.h"
#include "shared/record_ptrs.h"
#include "shared/game_work.h"

#include "dungeon/level/sample_terrain_surface_height.h"
#include "dungeon/effect/mesh.h"
#include "sdk/libgte.h"
#include "dungeon/level/movement_limits.h"

/* Rounds the sampled or fallback height up to a 64-unit boundary relative to the cell height. */
s16 round_sampled_height_to_cell_boundary(s32 grid_x, s32 grid_y) {
    MapGrid *grid_info;
    GameView *view;
    DungeonGenerationCell *cell_table;
    u16 cell_height;
    s16 height;
    s16 biased_height;

    grid_info = &g_game_work.map;
    view = &g_game_work.view;
    cell_table = generation_cells;
    grid_y = (s16)grid_y;
    grid_x = (s16)grid_x;
    cell_height = cell_table[(grid_y << grid_info->shiftX) + grid_x].height;
    height = sample_terrain_surface_height(view->camera_position.vx,
                                           view->camera_position.vy,
                                           view->camera_position.vz - HEIGHT_STEP);
    if (height <= TERRAIN_NO_FLOOR) {
        biased_height = height + 0x3F;
    } else {
        height = primary_actor_record->creature.ground_height;
        biased_height = height + 0x3F;
    }
    return (((cell_height + biased_height) & -0x40) - cell_height);
}
