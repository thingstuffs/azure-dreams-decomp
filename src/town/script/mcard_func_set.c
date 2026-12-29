#include "common.h"
#include "town/scene/script_hooks.h"
#include "shared/object_node.h"

#include "slus/resource_transition_task.h"
#include "town/scene.h"
#include "shared/object_node_flags.h"

/* Starts the memory card scene: its end is reported by NODE_TASK_DONE of the scene list anchor, cleared here. */
ObjectNodeHeader *mcard_func_set(void) {
    scene_object_list_anchor.flags &= ~NODE_TASK_DONE;
    return create_resource_transition_card(&scene_object_list_anchor);
}
