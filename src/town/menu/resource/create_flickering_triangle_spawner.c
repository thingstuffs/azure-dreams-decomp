#include "common.h"
#include "m2c_compat.h"
#include "engine/scene.h"
#include "town/menu/view_effect_state_g00567.h"

struct S_8003FE78;    /* extern */
extern M2C_UNK flickering_triangle_spawner_node;

/* Create the spawner object in its static node buffer, install its update, and clear its spawn countdown. */
void create_flickering_triangle_spawner(void) {
    ObjectNodeHeader *object;
    State *state;

    object = (ObjectNodeHeader *)initialize_scene_object_in_buffer(0x136, (&flickering_triangle_spawner_node), 0x49);
    state = NODE_BODY(object);
    object->update_callback = &spawn_flickering_triangles_from_view;
    state->spawn_cooldown = 0;
}
