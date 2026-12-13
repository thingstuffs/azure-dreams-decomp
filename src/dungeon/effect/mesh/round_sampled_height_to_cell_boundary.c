#include "common.h"
#include "dungeon/effect/mesh/generation_tile_bytes.h"
#include "shared/record_ptrs.h"
#include "shared/game_work.h"

#include "dungeon/level/terrain_surface_height_g00351.h"
#include "dungeon/effect/mesh.h"


/* Rounds the sampled or fallback height up to a 64-unit boundary relative to the cell height. */
s16 round_sampled_height_to_cell_boundary(s32 grid_x, s32 grid_y)
{
    MapGrid *grid_info;
    GameView *view;
    DungeonGenerationCell *cell_table;
    u16 cell_height;
    s32 height;
    s32 biased_height;

    grid_info = &g_game_work.map;
    view = &g_game_work.view;
    cell_table = generation_cells;
    grid_y = (s16)grid_y;
    grid_x = (s16)grid_x;
    cell_height = cell_table[(grid_y << grid_info->shiftX) + grid_x].value;
    height = sample_terrain_surface_height((u16)view->camera_position.camera_position_x,
                           (u16)view->camera_position.camera_position_y,
                           (u16)view->camera_position.camera_position_z - 0x20);
    if ((s16)height < 0x201) {
        biased_height = height + 0x3F;
    } else {
        height = (u16)primary_actor_record->ground_height;
        biased_height = height + 0x3F;
    }
    return (s16)(((cell_height + biased_height) & -0x40) - cell_height);
}

