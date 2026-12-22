#include "common.h"
#include "frontend/libcard/interfaces.h"
#include "frontend/libcard.h"
#include "main/data.h"

/*
 * Sums lookup values for 34 indices stored at two-byte intervals.
 * Each index byte is read at offset 0x33A4 from page_cursor and looked up in
 * card_saved_building_lookup_bytes. The literal address and the order of the addition are written this way to
 * match the original.
 */
s32 card_boot_sum_slot_lookup_values(void) {
    s32 sum = 0;
    s32 entry_index = 0;
    u8 *lookup_table = card_saved_building_lookup_bytes;
    /* BYTES: Walking the building_slots pairs directly changes the size of the lookup loop. */
    u8 *page_cursor = (u8 *)0x80010000;
    for (; entry_index < 0x22; entry_index++) {
        sum += *(u8 *)((s32)page_cursor[0x33A4] + (unsigned long)lookup_table);
        page_cursor += 2;
    }
    return sum;
}
