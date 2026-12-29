#include "common.h"
#include "engine/graphics.h"
#include "engine/scene.h"

extern ObjectNodeHeader *create_catalog_display_node(ObjectNodeHeader *owner);

/* Load the scene data, store the allocated node, and return it to the task dispatcher. */
ObjectNodeHeader *load_scene_and_create_catalog_display(SceneLoadBody *scene)
{
    ObjectNodeHeader *node;

    load_scene_texture_and_data(&scene->load_status);
    node = create_catalog_display_node(scene->task);
    scene->catalog_display_node = node;
    return node;
}
