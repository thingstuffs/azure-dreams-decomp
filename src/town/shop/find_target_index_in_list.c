#include "shared/town_building_ids.h"
#include "sdk/libc.h"
#include "common.h"
#include "town/shop.h"
#include "shared/game_state.h"


/* Returns the target byte's index in the copied list, or the terminator's index. */
s32 find_target_index_in_list(void) {
    u8 entries[6] = { 0x25, 0x26, 0x27, 0x28, 0x29, 0 };
    s32 index;
    s32 first_entry;
    s32 target;

    first_entry = entries[0];


    target = GAME_STATE->building_slots[TOWN_LOT_MONSTER_HUT][0];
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
