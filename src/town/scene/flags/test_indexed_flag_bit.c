#include "common.h"
#include "town/scene/flags.h"
#include "town/devkit.h"

/*
 * Returns zero for bit zero and one for bit one; other indices return the selected bit mask from
 * devkit_state_slots.
 */
s32 test_indexed_flag_bit(s32 bit) {
    if (bit != 0) {
        if (bit != 1) {
            s32 index = bit / 32;
            return devkit_state_slots[0]->words[index] & (1 << (bit % 32));
        }
        return 1;
    }
    return 0;
}
