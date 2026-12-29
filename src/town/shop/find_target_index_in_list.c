#include "shared/town_building_ids.h"
#include "sdk/libc.h"
#include "common.h"
#include "town/shop.h"
#include "shared/game_state.h"


/* The size of the monster hut that stands, 0 to 4; 5 when there is none. */
s32 get_monster_hut_size_index(void) {
    u8 entries[6] = {
        TOWN_BUILDING_MONSTER_HUT, TOWN_BUILDING_HUT, TOWN_BUILDING_HUT_2, TOWN_BUILDING_HUT_3, TOWN_BUILDING_HUT_4, 0
    };
    s32 index;
    s32 first_entry;
    s32 target;

    first_entry = entries[0];


    target = GAME_STATE->building_slots[TOWN_LOT_MONSTER_HUT][BUILDING_SLOT_CURRENT];
    index = 0;
    if (first_entry != 0) {
        do {
            if (entries[index] == target) {
                return index;
            }
            index++;
        } while (entries[index] != 0);
    }
    return index;
}
