#include "common.h"
#include "shared/object_flags.h"
#include "shared/object_node.h"
#include "engine/menu.h"

/* Sets bit 0x8000 in the object and global flags when the object exists. */
void set_object_cleanup_flag(ObjectNodeHeader *object)
{
    if (object != 0) {
        u16 flags = object->flags;
        int global_flags = object_flag_block.flags;
        object->flags = flags | 0x8000;
        object_flag_block.flags = global_flags | 0x8000;
    }
}
