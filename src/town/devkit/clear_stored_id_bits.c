#include "common.h"
#include "town/devkit.h"

/* Clears bitmap bits for three pairs of stored IDs. */
void clear_stored_id_bits(void)
{
    s32 slot;
    s32 slot_offset;

    for (slot = 1; slot < 4; slot++) {
        s32 first_id;
        s32 second_id;
        s32 first_index;
        s32 second_index;

        slot_offset = slot;
        slot_offset <<= 1;
        first_id = devkit_overlay_page.target_ids[slot];
        first_index = first_id / 32;
        devkit_state_block_pointer->flag_bits[first_index] &= ~(1 << (first_id % 32));
        /* BYTES: source_ids[slot] makes a second stepping pointer; the original adds the offset. */
        second_id = *(s16 *)((u8 *)devkit_overlay_page.source_ids + slot_offset);
        second_index = second_id / 32;
        devkit_state_block_pointer->flag_bits[second_index] &= ~(1 << (second_id % 32));
    }
}
