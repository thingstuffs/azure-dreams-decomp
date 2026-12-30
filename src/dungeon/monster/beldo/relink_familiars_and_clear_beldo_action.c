
struct ObjectNodeHeader;
#include "common.h"
#include "shared/record_ptrs.h"
#include "shared/object_node.h"
#include "dungeon/monster/beldo.h"
#include "dungeon/monster/beldo/command_ticks_data.h"
#include "dungeon/level.h"
#include "shared/actor_action_flags.h"

/* Clear Beldo's pending action and put the player's familiars back into the actor ring. */
void relink_familiars_and_clear_beldo_action(void) {
    s16 slot;
    ActorRecord *familiar;
    ActorRecord *actor;

    actor = NODE_BODY(beldo_active_entity);
    actor->creature.action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
    remove_scene_actor();
    for (slot = 0; slot < 2; slot++) {
        familiar = dungeon_player_actor->actor.tail.player.familiars[slot];
        if (familiar != NULL) {
            insert_node_before_primary_actor(NODE_HEADER(familiar));
        }
    }
}
