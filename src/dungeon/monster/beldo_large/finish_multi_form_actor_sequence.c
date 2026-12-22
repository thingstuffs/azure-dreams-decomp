
struct ObjectNodeHeader;
#include "common.h"
#include "shared/game_state.h"
#include "dungeon/monster/beldo_large_data.h"
#include "shared/record_ptrs.h"
#include "shared/dungeon_status.h"
#include "dungeon/item.h"
#include "dungeon/monster/beldo_large.h"
#include "dungeon/level.h"
#include "shared/actor_action_flags.h"



/* End the floor: clear the visible flags, run the two teardown passes and release both resident objects. */
void finish_multi_form_actor_sequence(void)
{
    s32 i;
    ActorRecord *familiar;
    ActorRecord *object;

    object = NODE_BODY(beldo_actor_nodes);
    g_dungeon_status.activity_counts.parts.pending_action_count = g_dungeon_status.activity_counts.parts.pending_action_count - 1;
    object->action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
    GAME_STATE->log.head.flags &= 0xFFF6;
    reset_timed_sequence_data();
    func_8016ECFC();
    i = 0;
    do {
        familiar = dungeon_actor_ring_anchor->tail.player.familiars[i];
        if (familiar != 0) {
            insert_node_before_primary_actor(NODE_HEADER(familiar));
        }
        i++;
    } while (i < 2);
}
