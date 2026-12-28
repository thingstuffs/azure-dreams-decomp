#include "shared/entity.h"
#include "shared/record_ptrs.h"
#include "common.h"
#include "dungeon/actor/object.h"


/* Returns the menu slot that holds the actor, or -1. The scan reads four words; the last two lie past the
 * two menu slots. */
s16 find_replaced_familiar_slot(ActorRecord *target_actor) {
    PlayerRecord *player = (PlayerRecord *)dungeon_player_actor;
    s32 slot;

    for (slot = 0; slot < 4; slot++) {
        if (player->replaced_familiars[slot] == target_actor) {
            return slot;
        }
    }
    return -1;
}
