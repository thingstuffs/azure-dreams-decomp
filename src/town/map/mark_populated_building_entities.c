#include "common.h"
#include "shared/game_state.h"
#include "town/map/building_grid.h"
#include "town/map.h"
#include "town/map/variant_data.h"
#include "town/menu/window.h"
#include "shared/town_building_ids.h"

/* For nonzero building IDs in lots 0 through 32, pass the lot coordinates and tile entry to
 * apply_building_tile_entry_b and mark the building record. */
void mark_populated_building_entities(void) {
    s32 entry_index = 0;
    TownBuildingRecord *entities = town_building_records;
    TownBuildingSlotRectangle *slot_rectangle = town_building_slot_rectangles;
    u8 entity_id;

    do {
        entity_id = GAME_STATE->building_slots[entry_index][BUILDING_SLOT_CURRENT];
        if (entity_id != 0) {
            apply_building_tile_entry_b(slot_rectangle->x, slot_rectangle->y,
                                        entities[entity_id].tile_entry);
            entity_id = GAME_STATE->building_slots[entry_index][BUILDING_SLOT_CURRENT];
            entities[entity_id].referenced_by_lot = 1;
        }
        slot_rectangle++;
        entry_index++;
    } while (entry_index < TOWN_LOT_MONSTER_HUT);
}
