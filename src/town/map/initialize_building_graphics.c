#include "shared/game_work.h"
#include "shared/runtime_dispatch.h"
#include "common.h"
#include "engine/scene.h"
#include "sdk/libgpu.h"
#include "town/map.h"
#include "town/map/building_grid.h"
#include "slus/data.h"
#include "town/data.h"

/* Set up the town map grid, save the building textures and palette from video memory, update the active buildings and
 * load the map resources. */
void initialize_building_graphics(void)
{
    GameWork *game_work;
    RuntimeDispatchState *dispatch_state;
    RECT *image_rect, *first_rect, *palette_rect;
    u32 *image_data;
    MapGrid *map;
    s32 width, mask, shift_y;
    u16 image_width;
    u16 *cells;

    image_rect = &building_upload_rect;
    first_rect = image_rect;
    image_data = building_texture_frame_zero;
    game_work = &g_game_work;
    map = &game_work->map;
    mask = TOWN_GRID_MASK;
    width = TOWN_GRID_SPAN;
    map->shiftX = TOWN_GRID_SHIFT;
    map->maskX = mask;
    map->spanX = width;
    shift_y = TOWN_GRID_SHIFT;
    map->shiftY = shift_y;
    map->maskY = mask;
    map->spanY = width;
    dispatch_state = &runtime_dispatch_state;

    building_upload_rect.x = 0x328;
    image_rect->y = 0x80;
    image_width = BUILDING_FRAME_WORDS;
    image_rect->w = image_width;
    image_rect->h = BUILDING_STRIP_ROWS;
    dispatch_state->entry_flags &= TOWN_ENTRY_CLEAR_PLACE_MAP;
    StoreImage(first_rect, image_data);

    building_upload_rect.x = 0x330;
    image_rect->y = 0x80;
    image_rect->w = image_width;
    image_rect->h = BUILDING_STRIP_ROWS;
    StoreImage(image_rect, building_texture_backup);

    palette_rect = &building_upload_rect;
    building_upload_rect.x = 0;
    palette_rect->y = 0x1FB;
    palette_rect->w = BUILDING_CYCLE_COLORS;
    palette_rect->h = 1;
    StoreImage(palette_rect, building_palette_backup);
    DrawSync(GPU_SYNC_WAIT);

    cells = town_tile_grid;
    game_work->map.cells = cells;
    update_active_building_entries();
    runtime_load_packed_resource_chunks(0, town_map_resource_buffer);
}
