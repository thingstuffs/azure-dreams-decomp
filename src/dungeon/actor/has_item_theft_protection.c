#include "shared/actor_property_flags.h"
#include "common.h"
#include "shared/entity.h"
#include "shared/record_ptrs.h"
#include "dungeon/actor.h"

/* Returns 1 if item theft is blocked: for a party member by either of the player's familiars, else by the actor's own
 * talent. */
s32 has_item_theft_protection(ActorRecord *entity, ActorRecord *unused_actor) {
    if (entity->creature.property_flags & ACTOR_PARTY_MEMBER) {
        s32 index;
        for (index = COLLAR_SLOT_BLUE; index >= COLLAR_SLOT_RED; index--) {
            ActorRecord *linked = dungeon_player_actor->actor.tail.player.familiars[index];
            if (linked != NULL && (linked->creature.talent_flags & TALENT_GUARDS_PLAYER_ITEMS)) {
                return 1;
            }
        }
    } else if (entity->creature.talent_flags & TALENT_GUARDS_PLAYER_ITEMS) {
        return 1;
    }
    return 0;
}
