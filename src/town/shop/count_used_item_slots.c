#include "common.h"
#include "town/shop.h"
#include "shared/game_state.h"

/* Counts the initial nonzero words at 0x8001029C, stopping at the first zero or after 20 entries. */
#include "town/map/door/entry_and_transitions.h"

s32 count_used_item_slots(void) {
    s32 i;

    for (i = 0; i < CARRIED_ITEM_COUNT && GAME_STATE->item_list[i] != NULL; i++) {
    }
    return i;
}
