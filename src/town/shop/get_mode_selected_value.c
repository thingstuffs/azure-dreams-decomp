#include "sdk/libc.h"
#include "common.h"
#include "town/shop.h"


/* Return the selected value from the three global entries. */
s32 get_mode_selected_value(void) {
    u8 values[3];

    memcpy(values, home_rank_storage_capacities, 3);
    return values[get_player_homerank()];
}
