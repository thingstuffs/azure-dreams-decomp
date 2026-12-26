#include "common.h"
#include "shared/game_state.h"
#include "engine/scene.h"
#include "slus/data.h"
#include "town/shop.h"

/* Every familiar of the present hut is at home again. */
void reset_town_record_slots(void) {
    s32 table_index = find_target_index_in_list();
    s32 entry_count = town_record_capacities[table_index];
    s32 entry_index;

    for (entry_index = 0; entry_index < entry_count; entry_index++) {
        GAME_STATE->town_monsters[entry_index].taken_from_hut = 0;
    }
}
