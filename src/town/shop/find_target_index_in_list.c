#include "sdk/libc.h"
#include "common.h"
#include "town/shop.h"
#include "shared/game_state.h"


/* Returns the target byte's index in the copied list, or the terminator's index. */
s32 find_target_index_in_list(void) {
    u8 entries[6];
    u8 *cursor;
    s32 index;
    s32 first_entry;
    s32 target;

    memcpy(entries, town_monster_capacity_building_ids, sizeof(entries));
    first_entry = entries[0];


    target = GAME_STATE->building_slots[33][0];
    index = 0;
    if (first_entry != 0) {
        cursor = entries;
        do {
            if (*cursor == target) {
                return index;
            }
            cursor++;
            index++;
        } while (*cursor != 0);
    }
    return index;
}
