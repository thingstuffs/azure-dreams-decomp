#include "shared/town_building_ids.h"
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
    u32 current_id;
    u32 pending_id;
    u8 slot;
    s32 record_id;
    u8 pair_id;
    s32 slot_index;
    u8 partner_id;

    key = record_key;
    records_2 = town_building_records;
    record = records_2 + (key & 0xFF);
    has_match = 0;
    if (test_resident_bitmap_bit(record->availability_bit) == 0)
        return 0;
    switch (record->kind) {
    case BUILD_KIND_PARTNER:
    case BUILD_KIND_PARTNER_ALT:
    {
        TownBuildingRecord *records = town_building_records;
        s32 entry_id = key & 0xFF;
        pair_id = records[entry_id].partner_building_id;
        if (pair_id == 0)
            return 0;
        for (slot = 0; slot < TOWN_LOT_MONSTER_HUT; slot++) {
            if (GAME_STATE->building_slots[slot][BUILDING_SLOT_CURRENT] == pair_id &&
                GAME_STATE->building_slots[slot][BUILDING_SLOT_PENDING] != entry_id) return 1;
        }
        return 0;
    }
    case BUILD_KIND_HUT_UPGRADE:
    {
        TownBuildingRecord *records = town_building_records;
        s32 entry_id = key & 0xFF;
        partner_id = records[entry_id].partner_building_id;
        if (partner_id == 0)
            return 0;
        if (GAME_STATE->building_slots[TOWN_LOT_MONSTER_HUT][BUILDING_SLOT_CURRENT] == partner_id) {
            if (GAME_STATE->building_slots[TOWN_LOT_MONSTER_HUT][BUILDING_SLOT_PENDING] != entry_id)
                return 1;
        }
        return 0;
    }
    case BUILD_KIND_VACANT_LOT:
    {
        s32 excluded_id = 0;
        slot = 0;
        record_id = key & 0xFF;
        do {
            slot_index = slot;
            current_id = GAME_STATE->building_slots[slot_index][BUILDING_SLOT_CURRENT];
            if (current_id == record_id)
                return 0;
            pending_id = GAME_STATE->building_slots[slot_index][BUILDING_SLOT_PENDING];
            if (pending_id == record_id)
                return 0;
            if (town_building_slot_rectangles[slot_index].width == town_building_records[record_id].slot_width &&
                town_building_slot_rectangles[slot_index].height == town_building_records[record_id].slot_height &&
                current_id >= TOWN_BUILDING_FIRST_VACANT_LOT) {
                excluded_id = TOWN_BUILDING_CLOSED_LOT;
                if (current_id != excluded_id && pending_id == 0)
                    has_match = 1;
            }
            slot++;
        } while (slot < TOWN_LOT_MONSTER_HUT);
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
