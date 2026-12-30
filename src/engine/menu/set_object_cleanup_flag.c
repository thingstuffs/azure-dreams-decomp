#include "common.h"
#include "shared/object_node.h"
#include "engine/node/scene_slot.h"
#include "engine/menu.h"
#include "shared/object_node_flags.h"
#include "shared/object_flags.h"

/* Asks for the removal of the object, if there is one. */
void set_object_cleanup_flag(ObjectNodeHeader *object) {
    if (object != NULL) {
        u16 flags = object->flags;
        int global_flags = object_flag_block.flags;
        object->flags = flags | NODE_REMOVE;
        object_flag_block.flags = global_flags | OBJECT_REMOVE_PENDING;
    }
}
