#include "engine/object.h"
#include "engine/object/runtime_linked_node.h"

void unlink_owner_list_node(RuntimeLinkedNode *node) {
    node->backlink->next = node->next;
    node->next->backlink = node->backlink;
}
