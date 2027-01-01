#include "common.h"
#include "town/scene/list_setup.h"
#include "town/scene.h"

/* Initializes the object's scene collider with the position and bounds, and sets its mode to 1. */
void init_scene_script_collider(struct SceneCollider *collider, struct ObjectPosition *position,
                                struct CollisionBounds *bounds) {
    init_scene_list_node(collider, position, bounds);
    collider->mode = COLLIDER_SCRIPT;
}
