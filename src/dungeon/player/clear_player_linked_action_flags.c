#include "dungeon/player/saved_held_item_data.h"
#include "shared/actor_status_flags.h"
#include "common.h"
#include "shared/record_ptrs.h"
#include "shared/entity.h"
#include "dungeon/player.h"
#include "dungeon/player/held_item_kind_data.h"

/* Clear the root and linked object flags, saving and resetting held_item_record when the root flag is set. */
void clear_player_linked_action_flags(void) {
    PlayerRecord *root;
    ActorRecord *linkedObject;
    s32 held_item_word;
    s32 rootFlags;

    root = dungeon_player_actor;
    if (root->actor.creature.state_flags & ACTOR_CARRYING) {
        linkedObject = root->carried_or_pushed_object;
        if (linkedObject != NULL) {
            linkedObject->creature.state_flags &= ~ACTOR_LIFTED;
        }
        rootFlags = root->actor.creature.state_flags;
        held_item_word = *(s32 *)&held_item_record;
        CLEAR_ITEM_ENTRY(&held_item_record);
        root->actor.creature.state_flags = rootFlags & ~ACTOR_CARRYING;
        *(s32 *)&saved_held_item = held_item_word;
    }
}
