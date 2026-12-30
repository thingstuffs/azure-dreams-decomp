#include "engine/node.h"
#include "engine/object.h"
#include "engine/script.h"
#include "engine/message.h"
#include "engine/window/cursor_body.h"

/* Unlink each window body from the controller, draw and active lists. */
void remove_all_controller_nodes(ScriptController *controller) {
    RuntimeLinkedNode *head = &controller->object_list;
    RuntimeLinkedNode *node = head->next;

    while (node != head) {
        WindowNodeHead *owner = node->object;
        ObjectNodeHeader *object;

        if (owner->draw.render.model != NULL)
            clear_word(&owner->draw.render.model->in_use);
        unlink_owner_list_node(node);
        object = NODE_HEADER(owner);
        unlink_node(object);
        unlink_active_node(object);
        node = head->next;
    }
}
