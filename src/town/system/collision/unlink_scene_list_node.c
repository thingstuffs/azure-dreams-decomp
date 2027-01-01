#include "common.h"
#include "town/scene/collision.h"
#include "town/scene/object.h"
#include "town/scene/list_setup.h"

/* Unlink a linked node and clear its neighbor pointers. */
void unlink_scene_list_node(SceneCollider *node_record) {
    SceneCollider *node = node_record;
    SceneCollider *prev_node;

    prev_node = node->prev;
    if (prev_node != NULL) {
        prev_node->next = node->next;
        node->next->prev = node->prev;
        node->prev = NULL;
        node->next = NULL;
    }
}
