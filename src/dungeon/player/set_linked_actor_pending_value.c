#include "shared/actor_action_flags.h"
#include "common.h"
#include "shared/record_ptrs.h"
#include "dungeon/player.h"

/* Store the value with bit 15 set in the indexed entry's linked record. */
void set_linked_actor_pending_value(s32 entry_index, s32 value) {

    dungeon_actor_ring_anchor->tail.player.familiars[(s16)entry_index]->action_flags = value | ACTOR_ACTION_PENDING;
}
