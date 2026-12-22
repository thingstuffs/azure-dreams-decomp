#include "common.h"
#include "shared/game_state.h"
#include "town/map/building_grid_g00638.h"
#include "engine/object.h"
#include "town/map.h"
#include "town/map/variant_data.h"
#include "town/menu/window.h"

/* Implements CheckBuildBuildingLand by checking pair assignments and matching land attributes. */
s32 CheckBuildBuildingLand(s32 record_key) {
    TownBuildingRecord *records_2;
    s32 key;
    TownBuildingRecord *record;
    s32 has_match;
    u32 first_id;
    u32 second_id;
    s32 slot;
    s32 record_id;
    u8 pair_id;
    s32 slot_index;
    TownBuildingRecord *match_record;
    TownBuildingRecord *match_records;
    u8 single_id;

    key = record_key;
    records_2 = town_building_records;
    record = records_2 + (key & 0xFF);
    has_match = 0;
    if (test_resident_bitmap_bit(record->availability_bit) == 0)
        return 0;
    switch (record->kind) {
    case 4:
    case 8:
    {
        TownBuildingRecord *records = town_building_records;
        s32 entry_id = key & 0xFF;
        pair_id = records[entry_id].partner_building_id;
        if (pair_id == 0)
            return 0;
        slot = 0;
        do {
            if (GAME_STATE->building_slots[(u8)slot][0] == pair_id &&
                GAME_STATE->building_slots[(u8)slot][1] != entry_id) return 1;
            slot++;
        } while ((u8)slot < 0x21);
        return 0;
    }
    case 16:
    {
        TownBuildingRecord *records = town_building_records;
        s32 entry_id = key & 0xFF;
        single_id = records[entry_id].partner_building_id;
        if (single_id == 0)
            return 0;
        if (GAME_STATE->building_slots[33][0] == single_id) {
            if (GAME_STATE->building_slots[33][1] != entry_id)
                return 1;
        }
        return 0;
    }
    case 1:
    {
        s32 excluded_id = 0;
        slot = 0;
        /* BYTES: index from the save page before adding the building slot offset. */
        record_id = key & 0xFF;
        do {
            slot_index = slot & 0xFF;
            first_id = GAME_STATE->building_slots[slot_index][0];
            if (first_id == record_id)
                return 0;
            second_id = GAME_STATE->building_slots[slot_index][1];
            if (second_id == record_id)
                return 0;
            if (town_building_slot_rectangles[slot_index].width == town_building_records[record_id].slot_width &&
                town_building_slot_rectangles[slot_index].height == town_building_records[record_id].slot_height &&
                first_id >= 0x2D) {
                excluded_id = 0x30;
                if (first_id != excluded_id && second_id == 0)
                    has_match = 1;
            }
            slot++;
        } while ((u8)slot < 0x21);
        return has_match;
    }
    case 2:
    case 3:
    case 5:
    case 6:
    case 7:
    case 9:
    case 10:
    case 11:
    case 12:
    case 13:
    case 14:
    case 15:
    default:
        break;
    }
    return 0;
}
