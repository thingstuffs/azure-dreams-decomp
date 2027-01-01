#include "script_symbols.h"
#include "town/map/building_grid.h"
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
#include "shared/town_building_ids.h"

/* Read the tile data and clear F_funsui_sound. For populated lots 0 through 32, copy enabled tiles and set the flag
 * for tile entry 1 even if copying is disabled. */
void load_and_apply_town_building_tiles(void) {
    s32 slot_index;
    u8 entry_id;

    Control_CD(CdlReadN, &town_building_tiles_cd_parameters, NULL);
    drain_cd_command_queue();
    clear_resident_bitmap_bit(F_funsui_sound);
    for (slot_index = 0; slot_index < TOWN_LOT_MONSTER_HUT; slot_index++) {
        entry_id = GAME_STATE->building_slots[slot_index][BUILDING_SLOT_CURRENT];
        if (entry_id != 0) {
            if (town_building_records[entry_id].tile_entry_enabled != 0) {
                apply_building_tile_entry(town_building_slot_rectangles[slot_index].x,
                                          town_building_slot_rectangles[slot_index].y,
                                          town_building_records[entry_id].tile_entry);
            }
            entry_id = GAME_STATE->building_slots[slot_index][BUILDING_SLOT_CURRENT];
            if (town_building_records[entry_id].tile_entry == 1) {
                set_resident_bitmap_bit(F_funsui_sound);
            }
        }
    }
}
