#include "common.h"
#include "shared/game_state.h"
#include "town/shop.h"
#include "town/shop/item_lookup.h"
#include "town/data.h"
#include "slus/data.h"

/* sarch_koyaw_free: search for a free entry using the selected capacity. */
s32 sarch_koyaw_free(s32 unused_0, s32 unused_1, s32 unused_2, s32 unused_3) {
    s32 capacity_index;

    capacity_index = find_target_index_in_list();
    return find_free_entry_index(GAME_STATE->town_monster_entries, town_record_capacities[capacity_index]);
}
