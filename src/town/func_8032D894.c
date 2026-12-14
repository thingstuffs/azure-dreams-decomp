#include "common.h"
#include "town/scene/grid_queries.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"
#include "town/player.h"
#include "town.h"
#include "town/player/coordinates.h"
#include "sdk/libgte_matrix.h"
#include "town/map/variant_data.h"

/* Applies a target rectangle positioned at the given grid cell center. */
u32 is_position_near_grid_cell(s32 target_x, s32 target_y)
{
    TownSceneBanks *banks;
    SVECTOR current_rect;
    SVECTOR target_rect;
    s32 coord_offset;

    copy_scene_payload_position(&current_rect);
    target_x <<= 6;
    target_y <<= 6;
    current_rect.vz = 0;
    banks = town_scene_root->unk_30;
    coord_offset = banks->buildings[town_scene_root->entry_index].position_entry.origin_x + 0x20;
    target_x += coord_offset;
    target_rect.vx = target_x;
    banks = town_scene_root->unk_30;
    coord_offset = banks->buildings[town_scene_root->entry_index].position_entry.origin_y + 0x20;
    target_rect.vz = 0;
    target_y += coord_offset;
    target_rect.vy = target_y;
    return points_within_squared_threshold(&current_rect, &target_rect, 0x20);
}
