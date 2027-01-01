#include "common.h"

#include "engine/object.h"
#include "shared/game_state.h"
#include "script_symbols.h"

/* Set the bitmap bit selected by the low 16 bits of the ID, skipping IDs 0 and 1. */
void set_resident_bitmap_bit(s32 bit_id) {
    u32 raw_bit_id = bit_id;
    u32 bit_index = raw_bit_id & 0xFFFF;

    if (bit_index == snf_false) {
        return;
    }
    if (bit_index == snf_truth) {
        return;
    }
    GAME_STATE->event_flags[bit_index >> 5] |=
        1U << (raw_bit_id & 0x1F);
}
