#include "common.h"
#include "frontend/libcard/interfaces.h"
#include "frontend/libcard.h"
#include "main/data.h"
#include "shared/game_state.h"

/*
 * Sums lookup values for 34 indices stored at two-byte intervals.
 * Each index byte is read at offset 0x33A4 from page_cursor and looked up in
 * card_saved_building_lookup_bytes. The literal address and the order of the addition are written this way to
 * match the original.
 */
s32 card_boot_sum_slot_lookup_values(void) {
    s32 sum = 0;
    s32 i;

    for (i = 0; i < 0x22; i++) {
        sum += card_saved_building_lookup_bytes[GAME_STATE->building_slots[i][0]];
    }
    return sum;
}
