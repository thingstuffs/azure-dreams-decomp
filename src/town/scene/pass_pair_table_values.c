/* The same code as pass_pair_16_bit_table, linked at another address. */
#include "town/shop/state.h"
#include "common.h"
#include "town/scene.h"

#include "town/data.h"

/* Pass a pair of 16-bit table values to func_80000B90. */
void pass_pair_table_values(void) {
    s32 pair_offset;

    for (pair_offset = 4; pair_offset < 8; pair_offset += 4) {
        func_80000B90(*(u16 *)(D_FFFFFE94 + pair_offset + 0xF10));
        func_80000B90(*(u16 *)(D_FFFFFE94 + pair_offset + 0xF12));
    }
}
