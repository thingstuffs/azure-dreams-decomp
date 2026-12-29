#include "common.h"
#include "shared/game_state.h"
#include "town/shop.h"
#include "town/shop/item_lookup.h"
#include "town/data.h"
#include "slus/data.h"

/* Return the first empty monster slot within the current hut's capacity, or -1 if full. */
s32 sarch_koyaw_free(void) {
    s32 capacity_index;

    capacity_index = get_monster_hut_size_index();
    return find_free_entry_index(GAME_STATE->town_monster_entries, town_record_capacities[capacity_index]);
}
