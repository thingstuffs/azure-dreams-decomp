#include "common.h"
#include "shared/object_node.h"
#include "engine/node/scene_slot.h"
#include "engine/menu.h"

/* Sets bit 0x8000 in the object and global flags when the object exists. */
void set_object_cleanup_flag(ObjectNodeHeader *object)
{
    if (object != 0) {
        u16 flags = object->flags;
        int global_flags = D_800814A0;
        object->flags = flags | 0x8000;
        D_800814A0 = global_flags | 0x8000;
    }
}
