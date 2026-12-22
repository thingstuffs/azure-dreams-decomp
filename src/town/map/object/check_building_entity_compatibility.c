#include "common.h"
#include "town/map/building_grid_g00638.h"

#include "engine/object/test_resident_bitmap_bit_api.h"
#include "town/map/object.h"
#include "town/menu/window.h"
#include "town/map/variant_data.h"

/* Checks whether a record can use an entity based on its kind and existing links. */
s32 check_building_entity_compatibility(s32 record_id, s32 entity_id)
{
    s32 slot_index;
    TownBuildingRecord *entity_base;
    TownBuildingRecord *entity;
    TownBuildingSlotRectangle *record_base;
    TownBuildingSlotRectangle *record;

    entity_base = town_building_records;
    entity = &entity_base[(entity_id & 0xFF)];
    if (test_resident_bitmap_bit(entity->availability_bit) == 0) {
        return 0;
    }

    record_base = town_building_slot_rectangles;
    record = record_base + (record_id & 0xFF);
    if (record->width != entity->slot_width || record->height != entity->slot_height) {
        return 0;
    }
    if (GAME_STATE->building_slots[record_id & 0xFF][1] != 0) {
        return 0;
    }

    switch (record->kind) {
    case 0:
        return 0;

    case 1:
        if ((entity->kind & 1) == 0) {
            return 0;
        }
        for (slot_index = 0; (u32)(slot_index & 0xFF) < 0x21U; slot_index++) {
            if (GAME_STATE->building_slots[(u8)slot_index][0] == (entity_id & 0xFF) || GAME_STATE->building_slots[(u8)slot_index][1] == (entity_id & 0xFF)) {
                return 0;
            }
        }
        break;

    case 2:
    case 3:
    {
        s32 no_match;
        s32 other_entity_index;
        TownBuildingRecord *other_entity_base;
        no_match = 0;
        other_entity_base = town_building_records;
        other_entity_index = GAME_STATE->building_slots[record_id & 0xFF][0];
        if ((&other_entity_base[other_entity_index])->linked_building_id != (entity_id & 0xFF)) {
            return no_match;
        }
        break;
    }

    default:
        break;
    }
    return 1;
}
