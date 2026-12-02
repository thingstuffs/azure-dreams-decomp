#include "common.h"
#include "frontend/libcard/interfaces.h"

#include "engine/object/test_resident_bitmap_bit_api.h"                             /* extern */
#include "frontend/libcard.h"
#include "main/data.h"

/* Return a bitmask of the eight entries for which test_resident_bitmap_bit is nonzero. */
s32 card_boot_build_resident_bit_mask(void) {
    s16 *entry;
    s32 index;
    s32 result_mask;
    s32 bit;

    result_mask = 0;
    index = 0;
    bit = 1;
    entry = card_saved_flag_bit_indices;
    do {
        if (test_resident_bitmap_bit(*entry) != 0) {
            result_mask += bit << index;
        }
        index += 1;
        entry += 1;
    } while (index < 8);
    return result_mask;
}
