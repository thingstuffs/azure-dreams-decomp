#include "common.h"
#include "sdk/libgpu.h"
#include "shared/game_work.h"
#include "shared/runtime_dispatch.h"
#include "engine/scene.h"
#include "slus/data.h"
#include "town/data.h"
#include "town/map.h"
#include "town/map/building_grid.h"
#include "town/map/palette_frame_zero_data.h"
#include "town/map/variant_data.h"

/* Sets up the grid of the town map and the graphics of its buildings.
 *
 * Inferred to be one original file, not proven: the routines stand side by side on the disc. */

/* Set up the town map grid, save the building textures and palette from video memory, update the active buildings and
 * load the map resources. */
void init_building_graphics(void) {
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

    building_upload_rect.x = 808;
    image_rect->y = 128;
    image_width = BUILDING_FRAME_WORDS;
    image_rect->w = image_width;
    image_rect->h = BUILDING_STRIP_ROWS;
    dispatch_state->entry_flags &= TOWN_ENTRY_CLEAR_PLACE_MAP;
    StoreImage(first_rect, image_data);

    building_upload_rect.x = 816;
    image_rect->y = 128;
    image_rect->w = image_width;
    image_rect->h = BUILDING_STRIP_ROWS;
    StoreImage(image_rect, building_texture_backup);

    palette_rect = &building_upload_rect;
    building_upload_rect.x = 0;
    palette_rect->y = 507;
    palette_rect->w = BUILDING_CYCLE_COLORS;
    palette_rect->h = 1;
    StoreImage(palette_rect, building_palette_backup);
    DrawSync(GPU_SYNC_WAIT);

    cells = town_tile_grid;
    game_work->map.cells = cells;
    update_active_building_entries();
    runtime_load_packed_resource_chunks(0, town_map_resource_buffer);
}

static __inline__ s16 scene_below(s32 tile_entry, s32 bound) {
    return tile_entry < bound;
}

/* The special map palette is saved as a single strip in building_upload_rect. */
#define BUILDING_FRAME_PALETTE_COLORS 48 /* Save three palettes together for the three-frame palette animation */

/* Initialize town asset state and load graphics for the current scene. */
void init_building_scene_assets(void) {
    s32 special_kind;
    s32 below_kind_38;
    s32 single_row;
    s32 kind;
    s32 shift_y;
    u16 *cells;
    TownBuildingRecord *scene_table;
    TownBuildingRecord *kind_table;
    GameWork *state_base;
    MapGrid *map;
    RuntimeDispatchState *shared_state;
    RECT *upload_rect;
    u32 *image_data;

    upload_rect = &building_upload_rect;
    image_data = building_texture_frame_zero;
    state_base = &g_game_work;
    map = &state_base->map;
    map->shiftX = TOWN_GRID_SHIFT;
    map->maskX = TOWN_GRID_MASK;
    map->spanX = TOWN_GRID_SPAN;
    shift_y = TOWN_GRID_SHIFT;
    map->shiftY = shift_y;
    map->maskY = TOWN_GRID_MASK;
    map->spanY = TOWN_GRID_SPAN;
    shared_state = &runtime_dispatch_state;
    building_upload_rect.x = 808;
    upload_rect->y = 128;
    upload_rect->w = BUILDING_FRAME_WORDS;
    upload_rect->h = BUILDING_STRIP_ROWS;
    shared_state->entry_flags |= TOWN_ENTRY_PLACE_MAP;
    cells = building_map_grid_cells;
    StoreImage(upload_rect, image_data);

    single_row = 1;
    kind_table = town_map_variants;
    kind = kind_table[town_map_variant].tile_entry;
    special_kind = 0x21;
    if (kind != special_kind) {
        if (!scene_below(kind, 0x21) && kind < 0x29) {
            below_kind_38 = kind < 0x26;
            if (!below_kind_38) {
                building_upload_rect.x = 816;
                upload_rect->y = 128;
                upload_rect->w = BUILDING_FRAME_WORDS;
                upload_rect->h = BUILDING_STRIP_ROWS;
                StoreImage(upload_rect, building_texture_backup);
                building_upload_rect.x = 0;
                upload_rect->y = 507;
                upload_rect->w = BUILDING_CYCLE_COLORS;
                upload_rect->h = single_row;
                StoreImage(upload_rect, building_palette_backup);
            }
        }
    } else {
        building_upload_rect.x = 16;
        upload_rect->y = 449;
        upload_rect->w = BUILDING_FRAME_PALETTE_COLORS;
        upload_rect->h = single_row;
        StoreImage(upload_rect, building_palette_frame_zero);
    }

    DrawSync(GPU_SYNC_WAIT);
    map->cells = cells;
    clear_and_initialize_building_grid(cells);
    scene_table = town_map_variants;
    if (scene_table[town_map_variant].tile_entry != 0x29) {
        runtime_load_packed_resource_chunks(scene_table[town_map_variant].tile_entry, town_map_resource_buffer);
    }
}
