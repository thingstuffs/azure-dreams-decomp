#include "common.h"
#include "engine/scene/scene_load.h"
#include "shared/object_node.h"
#include "shared/object_flags.h"
#include "engine/graphics.h"
#include "engine/scene.h"

extern int D_800814A0; /* global 32-bit "used"/flags word */

/* When the task it started is done, loads the variant textures, tells its parent the same and asks to be removed. */
void propagate_task_flag_to_parent(SceneLoadBody *body)
{
    ObjectNodeHeader *entity;

    if (body->task->flags & NODE_TASK_DONE) {
        load_variant_texture_set();
        entity = body->parent;
        entity->flags |= NODE_TASK_DONE;
        {
            u16 *flags = &NODE_HEADER(body)->flags;
            *flags |= NODE_REMOVE;
        }
        D_800814A0 |= OBJECT_REMOVE_PENDING;
    }
}
