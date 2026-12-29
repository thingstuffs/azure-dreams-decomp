#include "common.h"
#include "shared/game_state.h"
#include "engine/scene.h"
#include "slus/data.h"
#include "town/shop.h"

/* Every familiar of the present hut is at home again. */
void clear_town_monster_taken_from_hut_flags(void) {
    s32 table_index = get_monster_hut_size_index();
    s32 entry_count = town_record_capacities[table_index];
    s32 entry_index;

    for (entry_index = 0; entry_index < entry_count; entry_index++) {
        GAME_STATE->town_monsters[entry_index].taken_from_hut = 0;
    }
}
