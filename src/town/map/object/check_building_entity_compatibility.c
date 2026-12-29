#include "common.h"
#include "town/map/building_grid_g00638.h"

#include "engine/object/test_resident_bitmap_bit_api.h"
#include "town/map/object.h"
#include "town/menu/window.h"
#include "town/map/variant_data.h"

enum {
    LOT_DISALLOWED = 0,
    LOT_UNIQUE_BUILDING = 1,
    LOT_REQUIRE_LINK_A = 2,
    LOT_REQUIRE_LINK_B = 3
};

/* Checks whether a record can use an entity based on its kind and existing links. */
s32 check_building_entity_compatibility(s32 slot_id, s32 entity_id)
{
    u8 slot_index;
    TownBuildingRecord *entity_base;
    TownBuildingRecord *entity;
    TownBuildingSlotRectangle *slot_rectangles;
    TownBuildingSlotRectangle *slot_rectangle;

    entity_base = town_building_records;
    entity = &entity_base[(entity_id & 0xFF)];
    if (test_resident_bitmap_bit(entity->availability_bit) == 0) {
        return 0;
    }

    slot_rectangles = town_building_slot_rectangles;
    slot_rectangle = slot_rectangles + (slot_id & 0xFF);
    if (slot_rectangle->width != entity->slot_width || slot_rectangle->height != entity->slot_height) {
        return 0;
    }
    if (GAME_STATE->building_slots[slot_id & 0xFF][1] != 0) {
        return 0;
    }

    switch (slot_rectangle->kind) {
    case LOT_DISALLOWED:
        return 0;

    case LOT_UNIQUE_BUILDING:
        if ((entity->kind & 1) == 0) {
            return 0;
        }
        for (slot_index = 0; slot_index < 0x21; slot_index++) {
            if (GAME_STATE->building_slots[slot_index][0] == (entity_id & 0xFF) || GAME_STATE->building_slots[slot_index][1] == (entity_id & 0xFF)) {
                return 0;
            }
        }
        break;

    case LOT_REQUIRE_LINK_A:
    case LOT_REQUIRE_LINK_B:
    {
        s32 no_match;
        no_match = 0;
        if (town_building_records[GAME_STATE->building_slots[slot_id & 0xFF][0]].linked_building_id != (entity_id & 0xFF)) {
            return no_match;
        }
        break;
    }

    default:
        break;
    }
    return 1;
}
