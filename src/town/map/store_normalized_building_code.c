#include "common.h"
#include "town/map.h"
#include "town/map/variant_data.h"
#include "shared/game_state.h"

/* Stores a normalized code in its designated slot, avoiding duplicate code 9 entries. */
void store_normalized_building_code(s32 code) {
    s8 stored_code;
    TownFiveWords slot_ids;
    s32 scan_count;

    stored_code = code;
    slot_ids = building_pair_indices;
    switch ((s16)code) {
    case 6:
    case 8:
    case 9:
    case 11:
    case 12:
    case 42:
    case 43:
        stored_code = 9;
        scan_count = 0;
        do {
            if (GAME_STATE->building_slots[slot_ids.value[scan_count]][0] == 9) return;
            if (GAME_STATE->building_slots[slot_ids.value[scan_count]][1] == 9) return;
            scan_count += 1;
        } while (scan_count < 5);
        for (scan_count = 0; scan_count < 5; scan_count++) {
            if (GAME_STATE->building_slots[slot_ids.value[scan_count]][1] == 0) {
                GAME_STATE->building_slots[slot_ids.value[scan_count]][1] = stored_code;
                return;
            }
        }
        return;
    default:
        return;
    case 55:
        stored_code = 0xA;
                /* fallthrough */
    case 10:
    case 44:
        GAME_STATE->building_slots[1][1] = stored_code;
        return;
    case 17:
    case 18:
        GAME_STATE->building_slots[2][1] = stored_code;
        return;
    case 56:
        stored_code = 3;
        GAME_STATE->building_slots[11][1] = stored_code;
        return;
    case 1:

    case 2:
    case 3:
    case 64:
    case 65:
    case 66:
        GAME_STATE->building_slots[11][1] = stored_code;
        return;
    case 57:
        stored_code = 2;
        GAME_STATE->building_slots[11][1] = stored_code;
        return;
    case 63:
        stored_code = 1;
        GAME_STATE->building_slots[11][1] = stored_code;
        return;
    case 4:
    case 5:
        GAME_STATE->building_slots[16][1] = stored_code;
        return;
    case 15:
    case 16:
        GAME_STATE->building_slots[17][1] = stored_code;
        return;
    case 7:
    case 45:
        GAME_STATE->building_slots[18][1] = stored_code;
        return;
    case 37:
    case 38:
    case 39:
    case 40:
    case 41:
        GAME_STATE->building_slots[33][1] = stored_code;
        break;
    }
}
