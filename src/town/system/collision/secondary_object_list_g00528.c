/* Secondary object list. */
#include "town/scene/secondary_object_list_g00528.h"
#include "town/scene.h"

/* Inserts the node immediately after the town_motion_list sentinel and updates both neighboring links. */
void prepend_motion_list_collider(SceneCollider *collider) {
    collider->prev = &town_motion_list;
    collider->next = town_motion_list.next;
    town_motion_list.next->prev = collider;
    town_motion_list.next = collider;
}

/* Inserts a node at the end of the doubly linked list, before the sentinel. */
void append_motion_list_collider(SceneCollider *collider) {
    collider->prev = town_motion_list.prev;
    collider->next = &town_motion_list;
    town_motion_list.prev->next = collider;
    town_motion_list.prev = collider;
}

/* Links the collider into the secondary list, stores its position and bounds, and makes it active with mode 0. */
void init_secondary_list_record(SceneCollider *collider, ObjectPosition *position, CollisionBounds *bounds) {
    prepend_motion_list_collider(collider);
    collider->position = position;
    collider->bounds = bounds;
    collider->active = 1;
    collider->mode = 0;
}
