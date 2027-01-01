#include "script_symbols.h"
#include "common.h"
#include "engine/object.h"
#include "town/shop.h"
#include "town/data.h"

/* Processes the terminated ID list, 54 evenly spaced IDs, and ID 0xD31. */
#include "town/map/door/entry_and_transitions.h"

void clear_resident_bit_patterns(void) {
    s32 list_index;
    s32 range_index;
    s16 flag;

    if (shop_resident_flag_ids[0] != 0) {
        for (list_index = 0; shop_resident_flag_ids[list_index] != 0; list_index++) {
            clear_resident_bitmap_bit(shop_resident_flag_ids[list_index]);
        }
    }

    for (range_index = 0; range_index < 54; range_index++) {
        flag = F_sbs01_top + range_index * (F_sbs02_top - F_sbs01_top);
        clear_resident_bitmap_bit(flag);
    }

    clear_resident_bitmap_bit(Ftt_top);
}
