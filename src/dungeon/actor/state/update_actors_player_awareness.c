#include "common.h"
#include "shared/object_node.h"
#include "shared/entity.h"
#include "shared/record_ptrs.h"
#include "dungeon/item.h"
#include "dungeon/item/state.h"

/* Updates the proximity state of every actor in the ring except its anchor, the player. */
void update_actors_player_awareness(s16 near_limit, s16 far_limit) {
    ActorRecord *actor;

    actor = NODE_BODY(dungeon_player_actor->actor.creature.next_actor_header);
    if (actor != &dungeon_player_actor->actor) {
        do {
            update_actor_proximity_flag(NODE_HEADER(actor)->sprite, actor, near_limit, far_limit,
                                        &actor->route_room);
            actor = NODE_BODY(actor->creature.next_actor_header);
        } while (actor != &dungeon_player_actor->actor);
    }
}
