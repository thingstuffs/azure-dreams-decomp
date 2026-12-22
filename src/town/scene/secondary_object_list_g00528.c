/* Secondary object list. */
#include "town/scene/secondary_object_list_g00528.h"
#include "town/scene.h"

/*
 * Inserts the node immediately before the town_motion_list sentinel and updates both neighboring
 * links.
 */
void append_secondary_list_node(SceneCollider *collider) {
    collider->prev = &town_motion_list;
    collider->next = town_motion_list.next;
    town_motion_list.next->prev = collider;
    town_motion_list.next = collider;
}

/* Inserts a node at the front of the doubly linked list. */
void prepend_secondary_list_node(SceneCollider *collider) {
    collider->prev = town_motion_list.prev;
    collider->next = &town_motion_list;
    town_motion_list.prev->next = collider;
    town_motion_list.prev = collider;
}

/*
 * Appends the record to the secondary list, stores the two supplied values, sets byte 0x15 to one,
 * and clears mode byte 0x14.
 */
void init_secondary_list_record(SceneCollider *collider, ObjectPosition *position, CollisionBounds *bounds) {
    append_secondary_list_node(collider);
    collider->position = position;
    collider->bounds = bounds;
    collider->active = 1;
    collider->mode = 0;
}
