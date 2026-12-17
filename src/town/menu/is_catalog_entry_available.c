#include "common.h"
#include "town/menu.h"
#include "shared/game_state.h"
#include "town/menu/catalog_cursor_data.h"


/* Return the low bit of the packed two-bit flag selected by the lookup table. */
u8 is_catalog_entry_available(s32 index) {
    u8 flag_index;

    index &= 0xFF;
    flag_index = catalog_entry_flag_indices[index];
    return (GAME_STATE->catalog_flags[flag_index >> 2] >> ((flag_index & 3) * 2)) & 1;
}
