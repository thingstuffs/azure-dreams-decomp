#include "common.h"
#include "frontend/libcard/interfaces.h"
#include "frontend/libcard.h"
#include "main/data.h"
#include "shared/game_state.h"

/*
 * Sums the lookup values of the 34 building slots: the first byte of each slot is an index into
 * card_saved_building_lookup_bytes.
 */
s32 card_boot_sum_slot_lookup_values(void) {
    s32 sum = 0;
    s32 i;

    for (i = 0; i < TOWN_LOT_COUNT; i++) {
        sum += card_saved_building_lookup_bytes[GAME_STATE->building_slots[i][BUILDING_SLOT_CURRENT]];
    }
    return sum;
}
