/* prepend scene list node g01118
 * Original-file evidence: inferred (adjacency/recipe/locality), inferred-weak - CL:town/func_80091840.
 */
#include "town/scene/object/prepend_scene_list_node_g01118.h"
#include "town/scene/object.h"

/* Insert a nonnull node immediately after the list head. */
s32 prepend_scene_list_node(SceneCollider *node) {
    u32 page = 0x800D0000;

    if (node != NULL) {
        SceneCollider *head;
        head = &town_actor_control.collider.head;
        node->prev = head;
        node->next = head->next;
        head->next->prev = node;
        head->next = node;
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
void init_scene_list_node(void *record, struct ObjectPosition *position, struct CollisionBounds *bounds) {
    SceneCollider *node = record;
    if (prepend_scene_list_node(node) != 0) {
        node->position = position;
        node->bounds = bounds;
        node->active = 1;
        node->mode = 0;
    }
}
