#include "shared/actor_action_flags.h"
#include "common.h"
#include "shared/record_ptrs.h"
#include "dungeon/player.h"

/* Replace the selected familiar's action flags with the requested action and set the pending bit. */
void set_linked_actor_pending_value(s32 entry_index, s32 value) {

    dungeon_player_actor->actor.tail.player.familiars[(s16)entry_index]->creature.action_flags =
        value | ACTOR_ACTION_PENDING;
}
