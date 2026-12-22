
struct ObjectNodeHeader;
#include "common.h"
#include "shared/record_ptrs.h"
#include "shared/object_node.h"
#include "dungeon/monster/beldo.h"
#include "dungeon/monster/beldo/command_ticks_data.h"
#include "dungeon/level.h"
#include "shared/actor_action_flags.h"


/* Clear the state flag, run the shared update, and process both occupied object slots. */
void release_beldo_effect_slots(void)
{
    s16 slot;
    void *object;
    ActorRecord *state;

    slot = 0;
    state = NODE_BODY(beldo_active_entity);
    state->action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
    func_80173A48();
    do {
        object = dungeon_actor_ring_anchor->tail.player.familiars[slot];
        if (object != 0) {
            insert_node_before_primary_actor(NODE_HEADER(object));
        }
        slot++;
    } while (slot < 2);
}
