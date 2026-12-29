#include "common.h"
#include "shared/game_state.h"
#include "town/map/building_grid_g00638.h"
#include "town/map.h"
#include "town/map/variant_data.h"
#include "town/menu/window.h"

/* For each occupied building slot, passes its position and the building's tile entry to func_800B7B48 and sets the
 * building's marked flag. */
void mark_populated_building_entities(void)
{
    s32 entry_index = 0;
    TownBuildingRecord *entities = town_building_records;
    TownBuildingSlotRectangle *slot_rectangle = town_building_slot_rectangles;
    u8 entity_id;

    do {
        entity_id = GAME_STATE->building_slots[entry_index][0];
        if (entity_id != 0) {
            func_800B7B48(slot_rectangle->x, slot_rectangle->y,
                          entities[entity_id].tile_entry);
            entity_id = GAME_STATE->building_slots[entry_index][0];
            entities[entity_id].marked = 1;
        }
        slot_rectangle++;
        entry_index++;
    } while (entry_index < 0x21);
}
