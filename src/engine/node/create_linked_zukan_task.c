#include "shared/object_node.h"
#include "common.h"
#include "engine/node.h"
#include "engine/scene.h"

/* Allocates a scene-load task node linked to the parent node, or returns NULL. */
struct ObjectNodeHeader *create_linked_zukan_task(ObjectNodeHeader *parent) {
    ObjectNodeHeader *task = alloc_flagged_object_node(0);
    SceneLoadBody *load;

    if (task != NULL) {
        load = NODE_BODY(task);
        load->parent = parent;
        task->flags &= ~NODE_TASK_DONE;
        parent->flags &= ~NODE_TASK_DONE;
        load->task = task;
        load->load_status = 0;
        task->update_callback = start_scene_load_task;
    }
    return task;
}
