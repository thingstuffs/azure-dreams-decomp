#include "common.h"
#include "town/scene.h"

#include "town/data.h"
#include "shared/object_node_flags.h"

/* mcard_end_check: return the masked 0x2000 flag from D_800834B6. */
s32 mcard_end_check(void) {
    return scene_object_list_anchor.flags & NODE_TASK_DONE;
}
