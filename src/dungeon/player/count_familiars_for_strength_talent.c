#include "dungeon/player.h"
#include "common.h"
#include "shared/record_ptrs.h"
#include "dungeon/actor/object.h"
#include "shared/actor_property_flags.h"

/* Counts the player's filled familiar slots while the player has the Strength Increased talent; zero for anyone
 * else. */
s32 count_familiars_for_strength_talent(ActorRecord *entity) {
    s32 slot_index;
    s32 active_count;

    active_count = 0;
    if (entity == &dungeon_player_actor->actor) {
        slot_index = COLLAR_SLOT_BLUE;
        do {
            /*
             * BUG: this counts familiar slots but tests Koh's talent flags. Test each familiar instead; their
             * Strength increased bonus is otherwise lost.
             * Found and documented by the Azure Dreams community
             * (adrando.com/guide/bugs.html).
             */
            if ((entity->tail.player.familiars[slot_index] != NULL) &&
                (dungeon_player_actor->actor.creature.talent_flags & TALENT_STRENGTH_INCREASED)) {
                active_count += 1;
            }
            slot_index -= 1;
        } while (slot_index >= COLLAR_SLOT_RED);
    }
    return active_count;
}
