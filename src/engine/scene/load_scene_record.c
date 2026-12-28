#include "common.h"
#include "engine/graphics.h"
#include "engine/scene.h"

extern void *create_catalog_display_node(void *a0);

/* Load the scene data, store the allocated node, and return it to the task dispatcher. */
void *load_scene_and_create_catalog_display(SceneLoadBody *scene)
{
    void *node;

    load_scene_texture_and_data(&scene->load_status);
    node = create_catalog_display_node(scene->task);
    scene->catalog_display_node = node;
    return node;
}
