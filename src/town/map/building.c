#include "common.h"
#include "shared/game_state.h"
#include "town/map/building_grid_g00638.h"
#include "engine/object.h"
#include "town/map.h"
#include "town/menu/window.h"

/* CheckBuildBuildingLandNo collects eligible land slots for a building and returns their count. */
s32 CheckBuildBuildingLandNo(u8 record_key, s8 *slots_out)
{
    TownBuildingRecord *records_2;
    s8 *slots_start;
    TownBuildingRecord *record;
    u8 slot_count;
    s32 slot;
    s32 record_id;
    s32 slot_index;
    u32 first_id;
    u32 second_id;
    u8 single_id;

    slot_count = 0;
    records_2 = town_building_records;
    record = records_2 + (record_key & 0xFF);
    slots_start = slots_out;
    if (test_resident_bitmap_bit(record->availability_bit) == 0) {
        return 0;
    }

    switch (record->kind) {
    case 4:
    case 8:
    {
        u32 selected_id;

        TownBuildingRecord *records = town_building_records;
        selected_id = record_key & 0xFF;
        if (records[selected_id].partner_building_id == 0) {
            break;
        }
        slot = 0;
        do {
            if ((GAME_STATE->building_slots[(u8)slot][0] == records[selected_id].partner_building_id) &&
                (GAME_STATE->building_slots[(u8)slot][1] != selected_id)) {
                *slots_out++ = slot;
                slot_count++;
            }
            slot++;
        } while ((u8)slot < 0x21);
        *slots_out = 0;
        return (u8)slot_count;
    }
    case 16:
    {
        TownBuildingRecord *records = town_building_records;
        s32 entry_id = record_key & 0xFF;
        single_id = records[entry_id].partner_building_id;
        if (single_id == 0)
            break;
        if (GAME_STATE->building_slots[33][0] == single_id) {
            if (GAME_STATE->building_slots[33][1] != entry_id) {
                *slots_out++ = 0xB;
                slot_count++;
            }
        }
        break;
    }
    case 1:
    {
        s32 excluded_id = 0;
        slot = 0;
        /* BYTES: index from the save page before adding the building slot offset. */
        record_id = record_key & 0xFF;
        do {
            slot_index = slot & 0xFF;
            first_id = GAME_STATE->building_slots[slot_index][0];
            if (first_id == record_id || (second_id = GAME_STATE->building_slots[slot_index][1], second_id == record_id)) {
                slots_out = slots_start;
                slot_count = 0;
                break;
            }
            if (town_building_slot_rectangles[slot_index].width == town_building_records[record_id].slot_width &&
                town_building_slot_rectangles[slot_index].height == town_building_records[record_id].slot_height &&
                first_id >= 0x2D) {
                excluded_id = 0x30;
                if (first_id != excluded_id && second_id == 0) {
                    *slots_out++ = slot;
                    slot_count++;
                }
            }
            slot++;
        } while ((u8)slot < 0x21);
        break;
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
    *slots_out = 0;
    return (u8)slot_count;
}
