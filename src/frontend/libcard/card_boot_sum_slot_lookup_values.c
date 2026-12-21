#include "common.h"
#include "frontend/libcard/interfaces.h"
#include "frontend/libcard.h"
#include "main/data.h"

/*
 * Sums lookup values for 34 indices stored at two-byte intervals.
 *
 * Shared-page absolute-address idiom (cf. reset_game_state_preserving_session_fields): the index
 * array at 0x800133A4 lives at offset 0x33A4 within the 0x80010000 page, walked two bytes per
 * iteration. The byte read there indexes the card_saved_building_lookup_bytes lookup table. The lookup base is bound to
 * a live pointer first so it is materialized ahead of the page base, and the index is added as the
 * first operand so the sum lands in retail's addu order.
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
