#include "common.h"
#include "town/scene/list_setup.h"
#include "m2c_compat.h"
#include "shared/town_object.h"
#include "town/scene.h"



/*
 * Initializes the scene-list record with the supplied values and sets its mode byte at offset 0x14
 * to 2.
 */
void init_scene_node_mode_2(void *record, struct ObjectPosition *position, struct CollisionBounds *bounds) {
    SceneCollider *node = record;
    init_scene_list_node(record, position, bounds);
    node->mode = 2;
}
