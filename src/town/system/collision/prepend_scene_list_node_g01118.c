/* prepend scene list node g01118 */
#include "town/scene/object/prepend_scene_list_node_g01118.h"
#include "town/scene/object.h"

/* Insert a nonnull node immediately after the list head. */
s32 prepend_scene_list_node(SceneCollider *collider) {

    if (collider != NULL) {
        SceneCollider *head;
        head = &town_actor_control.collider.head;
        collider->prev = head;
        collider->next = head->next;
        head->next->prev = collider;
        head->next = collider;
        return 1;
    }
    return 0;
}

/* Insert a non-null node before the global list sentinel. */
s32 append_scene_list_node(TownSceneListNode *node) {
    TownSceneListNode *head;
    TownSceneListNode *sentinel;

    if (node != NULL) {
        sentinel = &town_actor_control.collider.head;
        head = sentinel->prev;
        node->next = sentinel;
        node->prev = head;
        sentinel->prev->next = node;
        sentinel->prev = node;
        return 1;
    }
    return 0;
}

/*
 * On successful scene-list insertion, stores the two supplied values, marks byte 0x15 present, and
 * clears mode byte 0x14.
 */
void init_scene_list_node(struct SceneCollider *collider, struct ObjectPosition *position, struct CollisionBounds *bounds) {
    if (prepend_scene_list_node(collider) != 0) {
        collider->position = position;
        collider->bounds = bounds;
        collider->active = 1;
        collider->mode = 0;
    }
}
