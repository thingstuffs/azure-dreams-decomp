#include "sdk/libc.h"
#include "common.h"
#include "town/shop.h"


/* Return the storage capacity for home ranks 0, 1 and 2 as 10, 30 and 60 respectively. */
s32 get_storage_capacity_by_home_rank(void) {
    u8 storage_capacities[3] = { 10, 30, 60 };

    return storage_capacities[get_player_homerank()];
}
