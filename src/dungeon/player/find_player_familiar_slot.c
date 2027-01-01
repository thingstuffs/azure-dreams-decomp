#include "dungeon/item/actor_target.h"
#include "common.h"
#include "shared/record_ptrs.h"
#include "dungeon/item.h"

/* Returns the slot (0 to 3) that holds the actor among the player's familiars, or -1 if none does. */
s16 find_player_familiar_slot(ActorRecord *actor) {
    s32 slot;

    for (slot = 0; slot < 4; slot++) {
        if (dungeon_player_actor->actor.tail.player.familiars[slot] == actor) {
            return slot;
        }
    }
    return -1;
}
