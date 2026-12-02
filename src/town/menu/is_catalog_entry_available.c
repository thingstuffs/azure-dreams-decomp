#include "common.h"
#include "town/menu.h"

extern u8 catalog_entry_flag_indices[];

/* Return the low bit of the packed two-bit flag selected by the lookup table. */
u8 is_catalog_entry_available(s32 index) {
    u8 flag_index;

    index &= 0xFF;
    flag_index = catalog_entry_flag_indices[index];
    return (((u8 *)0x80013614)[flag_index >> 2] >> ((flag_index & 3) * 2)) & 1;
}
