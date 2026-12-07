#include "common.h"

#include "engine/object.h"
#include "shared/game_state.h"

/* Clears the indexed bit in the fixed flag array, except for indices zero and one. */
void clear_resident_bitmap_bit(s32 flag_id) {
    u32 flag_value = flag_id;
    u32 flag_index = flag_value & 0xFFFF;
    u32 bit_mask = 1;

    if (flag_index == 0) {
        return;
    }
    if (flag_index == bit_mask) {
        return;
    }
    GAME_STATE->event_flags[flag_index >> 5] &=
        ~(bit_mask << (flag_value & 0x1F));
}
