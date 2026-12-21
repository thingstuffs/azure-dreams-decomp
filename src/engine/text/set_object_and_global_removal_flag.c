#include "common.h"
#include "shared/object_node_flags.h"
#include "engine/node/scene_slot.h"
#include "engine/text.h"

/* Sets bit 0x8000 in the object and global flags when the object exists. */
void set_object_and_global_removal_flag(struct ObjectNodeHeader *node)
{
    if (node != 0) {
        int *const object_flag_block = &D_800814A0;
        int global_flags = *object_flag_block;
        node->flags |= NODE_REMOVE;
        *object_flag_block = global_flags | NODE_REMOVE;
    }
}
