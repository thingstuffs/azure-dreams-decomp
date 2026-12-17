/* Grid rectangle preset and its file-private helper. */
#include "common.h"
#include "shared/vector.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"
#include "town/player/coordinates.h"
#include "town/map/variant_data.h"
#include "town/player.h"

/* Scales a tile target by 64, adds the grid origin and 32, then tests it against the current position. */
static u32 is_position_near_grid_cell(s32 target_x, s32 target_y)
{
    SVECTOR current_rect;
    SVECTOR target_rect;
    s32 coord_offset;

    copy_scene_payload_position(&current_rect);
    target_x <<= 6;
    target_y <<= 6;
    current_rect.vz = 0;
    coord_offset = ((TownSceneBanks *)town_scene_root->unk_30)->buildings[
        town_scene_root->entry_index].position_entry.origin_x + 0x20;
    target_x += coord_offset;
    target_rect.vx = target_x;
    coord_offset = ((TownSceneBanks *)town_scene_root->unk_30)->buildings[
        town_scene_root->entry_index].position_entry.origin_y + 0x20;
    target_rect.vz = 0;
    target_y += coord_offset;
    target_rect.vy = target_y;
    return points_within_squared_threshold(&current_rect, &target_rect, 0x20);
}

/* Include the public prototypes after the file-private definition to keep its internal linkage. */
#include "town/scene/grid_queries.h"

/* Calls is_position_near_grid_cell with 0x10, 7. */
u32 is_position_near_fixed_grid_cell(void) {
    return is_position_near_grid_cell(0x10, 7);
}
