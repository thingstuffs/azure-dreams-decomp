#include "common.h"
#include "shared/object_flags.h"
#include "dungeon/monster/ghosh.h"
#include "dungeon/player/object.h"

// Detaches the scripted actor's record, marks its node for removal and clears the pointer to it.
void release_scripted_actor(void) {
    ObjectNodeHeader *node;
    ActorRecord *actor;

    node = ghosh_scripted_actor;
    if (node != NULL) {
        actor = NODE_BODY(node);
        detach_record_and_update_slot_state(actor);
        NODE_HEADER(actor)->flags |= NODE_REMOVE;
        ghosh_scripted_actor = NULL;
        object_flag_block.flags |= OBJECT_REMOVE_PENDING;
    }
}
