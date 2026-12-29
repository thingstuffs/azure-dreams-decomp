/* Initializes building scene state and loads the scene's graphics resources. */
#include "shared/runtime_dispatch.h"
#include "common.h"
#include "shared/game_work.h"
#include "engine/scene.h"
#include "sdk/libgpu.h"
#include "town/map.h"
#include "town/map/palette_frame_zero_data.h"
#include "town/data.h"
#include "town/map/variant_data.h"


#include "slus/data.h"

/* Returns whether scene is less than bound. */
static __inline__ s16 scene_below(s32 scene, s32 bound)
{
    return scene < bound;
}

/* Initialize town asset state and load graphics for the current scene. */
void initialize_building_scene_assets(void) {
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
    map->shiftX = 7;
    map->maskX = 0x7F;
    map->spanX = 0x2000;
    shift_y = 7;
    map->shiftY = shift_y;
    map->maskY = 0x7F;
    map->spanY = 0x2000;
    shared_state = &runtime_dispatch_state;
    building_upload_rect.x = 0x328;
    upload_rect->y = 0x80;
    upload_rect->w = 8;
    upload_rect->h = 0x80;
    shared_state->entry_flags |= 1;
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
                building_upload_rect.x = 0x330;
                upload_rect->y = 0x80;
                upload_rect->w = 8;
                upload_rect->h = 0x80;
                StoreImage(upload_rect, building_texture_backup);
                building_upload_rect.x = 0;
                upload_rect->y = 0x1FB;
                upload_rect->w = 0x40;
                upload_rect->h = single_row;
                StoreImage(upload_rect, building_palette_backup);
            }
        }
    } else {
        building_upload_rect.x = 0x10;
        upload_rect->y = 0x1C1;
        upload_rect->w = 0x30;
        upload_rect->h = single_row;
        StoreImage(upload_rect, building_palette_frame_zero);
    }

    DrawSync(0);
    map->cells = cells;
    clear_and_initialize_building_grid(cells);
    scene_table = town_map_variants;
    if (scene_table[town_map_variant].tile_entry != 0x29) {
        runtime_load_packed_resource_chunks(scene_table[town_map_variant].tile_entry, town_map_resource_buffer);
    }
}
