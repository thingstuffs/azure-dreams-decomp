#include "shared/town_building_ids.h"
#include "common.h"
#include "shared/game_state.h"
#include "town/map/building_grid.h"
#include "engine/object.h"
#include "town/map.h"
#include "town/menu/window.h"

/* CheckBuildBuildingLandNo collects eligible land slots for a building and returns their count. */
s32 CheckBuildBuildingLandNo(u8 record_key, u8 *slots_out) {
    TownBuildingRecord *records_2;
    u8 *slots_start;
    TownBuildingRecord *record;
    u8 slot_count;
    u8 slot;
    s32 slot_index;
    u32 current_id;
    u8 partner_id;

    slot_count = 0;
    records_2 = town_building_records;
    record = records_2 + (record_key & 0xFF);
    slots_start = slots_out;
    if (test_resident_bitmap_bit(record->availability_bit) == 0) {
        return 0;
    }

    switch (record->kind) {
    case BUILD_KIND_PARTNER:
    case BUILD_KIND_PARTNER_ALT: {
        u32 selected_id;

        TownBuildingRecord *records = town_building_records;
        selected_id = record_key & 0xFF;
        if (records[selected_id].partner_building_id == 0) {
            break;
        }
        for (slot = 0; slot < TOWN_LOT_MONSTER_HUT; slot++) {
            if ((GAME_STATE->building_slots[slot][BUILDING_SLOT_CURRENT] == records[selected_id].partner_building_id) &&
                (GAME_STATE->building_slots[slot][BUILDING_SLOT_PENDING] != selected_id)) {
                *slots_out++ = slot;
                slot_count++;
            }
        }
        *slots_out = 0;
        return (u8)slot_count;
    }
    case BUILD_KIND_HUT_UPGRADE: {
        TownBuildingRecord *records = town_building_records;
        s32 entry_id = record_key & 0xFF;
        partner_id = records[entry_id].partner_building_id;
        if (partner_id == 0)
            break;
        if (GAME_STATE->building_slots[TOWN_LOT_MONSTER_HUT][BUILDING_SLOT_CURRENT] == partner_id) {
            if (GAME_STATE->building_slots[TOWN_LOT_MONSTER_HUT][BUILDING_SLOT_PENDING] != entry_id) {
                *slots_out++ = TOWN_LOT_PLAYER_HOME;
                slot_count++;
            }
        }
        break;
    }
    case BUILD_KIND_VACANT_LOT: {
        s32 excluded_id = 0;
        slot = 0;
        do {
            slot_index = slot;
            current_id = GAME_STATE->building_slots[slot_index][BUILDING_SLOT_CURRENT];
            if (current_id == record_key || GAME_STATE->building_slots[slot_index][BUILDING_SLOT_PENDING] ==
                                                record_key) {
                slots_out = slots_start;
                slot_count = 0;
                break;
            }
            if (town_building_slot_rectangles[slot_index].width == town_building_records[record_key].slot_width &&
                town_building_slot_rectangles[slot_index].height == town_building_records[record_key].slot_height &&
                current_id >= TOWN_BUILDING_FIRST_VACANT_LOT) {
                excluded_id = TOWN_BUILDING_CLOSED_LOT;
                if (current_id != excluded_id && GAME_STATE->building_slots[slot_index][BUILDING_SLOT_PENDING] == 0) {
                    *slots_out++ = slot;
                    slot_count++;
                }
            }
            slot++;
        } while (slot < TOWN_LOT_MONSTER_HUT);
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
