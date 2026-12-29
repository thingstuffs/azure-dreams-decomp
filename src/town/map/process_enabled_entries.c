#include "script_symbols.h"
#include "town/map/building_grid_g00638.h"
#include "common.h"
#include "shared/game_state.h"
#include "engine/cd.h"
#include "engine/object.h"
#include "slus.h"
#include "town/map.h"
#include "town/map/position.h"
#include "town/map/variant_data.h"
#include "town/menu/window.h"
#include "town/map/building_display_data.h"
#include "engine/cd_commands.h"

/* Read the building tile data, apply the tiles of the buildings in lots 0 to 32, and set F_funsui_sound if one of
 * them has tile entry 1. */
void load_and_apply_town_building_tiles(void) {
    s32 slot_index;
    u8 entry_id;

    Control_CD(CdlReadN, town_building_tiles_cd_parameters, 0);
    drain_cd_command_queue();
    clear_resident_bitmap_bit(F_funsui_sound);
    for (slot_index = 0; slot_index < 0x21; slot_index++) {
        entry_id = GAME_STATE->building_slots[slot_index][0];
        if (entry_id != 0) {
            if (town_building_records[entry_id].tile_entry_enabled != 0) {
                apply_building_tile_entry(town_building_slot_rectangles[slot_index].x, town_building_slot_rectangles[slot_index].y, town_building_records[entry_id].tile_entry);
            }
            entry_id = GAME_STATE->building_slots[slot_index][0];
            if (town_building_records[entry_id].tile_entry == 1) {
                set_resident_bitmap_bit(F_funsui_sound);
            }
        }
    }
}
