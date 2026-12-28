#include "common.h"
#include "town/scene.h"

#include "town/data.h"
#include "shared/object_node_flags.h"

/* mcard_end_check: Returns nonzero when NODE_TASK_DONE is set on the scene object list anchor. */
s32 mcard_end_check(void) {
    return scene_object_list_anchor.flags & NODE_TASK_DONE;
}
