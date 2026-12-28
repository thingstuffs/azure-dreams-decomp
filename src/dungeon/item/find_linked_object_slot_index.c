#include "dungeon/item/actor_target.h"
#include "common.h"
#include "shared/record_ptrs.h"
#include "dungeon/item.h"

/* Returns the slot (0 to 3) that holds the actor among the player's familiars, or -1 if none does. */
s16 find_player_familiar_slot(ActorRecord *target_value) {
    s32 slot;
    s16 match_index;

    slot = 0;
    do {
        if (dungeon_player_actor->tail.player.familiars[slot] != target_value) {
            slot++;
            continue;
        }
        match_index = slot;
        return match_index;
    } while (slot < 4);
    return -1;
}
