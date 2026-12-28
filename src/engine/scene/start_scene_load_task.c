#include "common.h"
#include "engine/scene.h"

/* Creates a task and, on success, updates the owner's existing task callback. */
void start_scene_load_task(SceneLoadBody *owner)
{
    ObjectNodeHeader *new_task = create_deferred_resource_transition_task(1, 0x1E, load_scene_and_create_catalog_display, owner);

    if (new_task != 0) {
        owner->task->update_callback = reload_variant_textures_and_finish_task;
    }
}
