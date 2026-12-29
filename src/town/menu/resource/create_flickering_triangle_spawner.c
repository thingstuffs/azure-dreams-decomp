#include "common.h"
#include "engine/scene.h"
#include "town/menu/view_effect_state_g00567.h"
#include "engine/node/scene_slot.h"


/* Create the spawner object in its static node buffer, install its update, and clear its spawn countdown. */
void create_flickering_triangle_spawner(void) {
    ObjectNodeHeader *object;
    FlickeringTriangleSpawner *spawner;

    object = initialize_scene_object_in_buffer(0x136, &flickering_triangle_spawner_node, SCENE_NODE_WORDS);
    spawner = NODE_BODY(object);
    object->update_callback = &spawn_flickering_triangles_from_view;
    spawner->spawn_cooldown = 0;
}
