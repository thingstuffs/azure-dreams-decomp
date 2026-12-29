#include "common.h"
#include "town/map/building_grid_g00638.h"
#include "town/map.h"
#include "town/map/variant_data.h"
#include "town/menu.h"
#include "town/map/building_tiles.h"
#include "shared/game_state.h"
#include "town/menu/window.h"
#include "shared/town_building_ids.h"

/* Rebuilds the script rectangle list from the default region and the buildings in lots 0 to 32, then creates the
 * entry builder. */
void initialize_building_region_resources(void) {
    s32 region_x;
    s32 region_y;
    s32 region_width;
    s32 region_height;
    s32 slot_index;
    u8 slot_counter;
    u8 resource_index;
    TownBuildingSlotRectangle *region;

    reset_script_rect_list();
    append_scaled_rect_to_script_list(0x3FU, 0U, 0x10U, 0x10U, &default_building_region_rectangle);
    for (slot_counter = 0; slot_counter < TOWN_LOT_MONSTER_HUT; slot_counter++) {
        slot_index = slot_counter;
        resource_index = GAME_STATE->building_slots[slot_index][BUILDING_SLOT_CURRENT];
        if (resource_index != 0) {
            town_building_records[resource_index].marked = 1;
            region = &town_building_slot_rectangles[slot_index];
            region_x = region->x;
            region_y = region->y;
            region_width = region->width;
            region_height = region->height;
            resource_index = GAME_STATE->building_slots[slot_index][BUILDING_SLOT_CURRENT];
            append_scaled_rect_to_script_list(region_x, region_y, region_width, region_height,
                          &town_building_records[resource_index].position_entry);
        }
    }
    create_town_spawn_and_camera_controller();
}
