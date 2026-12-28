#include "shared/game_work.h"
#include "shared/runtime_dispatch.h"
#include "common.h"
#include "engine/scene.h"
#include "sdk/libgpu.h"
#include "town/map.h"
#include "town/map/building_grid_g00638.h"
#include "slus/data.h"
#include "town/data.h"

/* Set up the town map grid, save the building textures and palette from video memory, update the active buildings and
 * load the map resources. */
void initialize_building_graphics(void)
{
    GameWork *base;
    RuntimeDispatchState *status;
    RECT *image_rect, *first_rect, *palette_rect;
    u32 *image_data;
    MapGrid *draw;
    s32 width, color, draw_setting;
    u16 image_width;
    void *draw_buffer;

    image_rect = &building_upload_rect;
    first_rect = image_rect;
    image_data = building_texture_frame_zero;
    base = &g_game_work;
    draw = &base->map;
    color = 0x7F;
    width = 0x2000;
    draw->shiftX = 7;
    draw->maskX = color;
    draw->spanX = width;
    draw_setting = 7;
    draw->shiftY = draw_setting;
    draw->maskY = color;
    draw->spanY = width;
    status = &runtime_dispatch_state;

    building_upload_rect.x = 0x328;
    image_rect->y = 0x80;
    image_width = 8;
    image_rect->w = image_width;
    image_rect->h = 0x80;
    status->entry_flags &= 0xFFFE;
    StoreImage(first_rect, image_data);

    building_upload_rect.x = 0x330;
    image_rect->y = 0x80;
    image_rect->w = image_width;
    image_rect->h = 0x80;
    StoreImage(image_rect, building_texture_backup);

    palette_rect = &building_upload_rect;
    building_upload_rect.x = 0;
    palette_rect->y = 0x1FB;
    palette_rect->w = 0x40;
    palette_rect->h = 1;
    StoreImage(palette_rect, building_palette_backup);
    DrawSync(0);

    draw_buffer = town_tile_grid;
    base->map.cells = draw_buffer;
    update_active_building_entries();
    runtime_load_packed_resource_chunks(0, town_map_resource_buffer);
}
