#include "sdk/libc.h"
#include "common.h"
#include "town/shop.h"


/* Return the selected value from the three global entries. */
s32 get_storage_capacity_by_home_rank(void) {
    u8 values[3] = { 10, 30, 60 };

    return values[get_player_homerank()];
}
