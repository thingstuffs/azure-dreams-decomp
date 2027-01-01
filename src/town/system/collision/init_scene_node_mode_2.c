#include "common.h"
#include "town/scene/list_setup.h"
#include "shared/town_object.h"
#include "town/scene.h"

/* Initializes the object's scene collider with the position and bounds, and sets its mode to 2. */
void init_scene_collider_face_and_stand(struct SceneCollider *collider, struct ObjectPosition *position,
                                        struct CollisionBounds *bounds) {
    init_scene_list_node(collider, position, bounds);
    collider->mode = COLLIDER_FACE_AND_STAND;
}
