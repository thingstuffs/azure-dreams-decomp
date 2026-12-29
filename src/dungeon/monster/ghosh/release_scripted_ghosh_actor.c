#include "common.h"
#include "shared/object_flags.h"
#include "dungeon/monster/ghosh.h"
#include "dungeon/player/object.h"

// Detaches the scripted actor's record, marks its node for removal and clears the pointer to it.
void release_scripted_actor(void) {
    void *node_or_actor;

    node_or_actor = ghosh_scripted_actor;
    if (node_or_actor != 0) {
        node_or_actor = NODE_BODY(node_or_actor);
        detach_record_and_update_slot_state(node_or_actor);
        NODE_HEADER(node_or_actor)->flags |= NODE_REMOVE;
        ghosh_scripted_actor = 0;
        object_flag_block.flags |= OBJECT_REMOVE_PENDING;
    }
}
