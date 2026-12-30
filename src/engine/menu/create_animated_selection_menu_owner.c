#include "shared/object_node.h"
#include "common.h"
#include "shared/object_flags.h"

#include "engine/menu.h"

#include "slus/data.h"

/* Create an owner with a cancel handler. If menu creation fails, mark the owner for removal and return null. */
ObjectNodeHeader *create_animated_selection_menu_owner(ObjectNodeHeader *actor, s32 initial_id) {
    ObjectNodeHeader *node = alloc_flagged_object_node(0);
    AnimatedSelectionMenuOwnerBody *body;

    if (node != NULL) {
        node->update_callback = handle_animated_selection_menu_cancel;
        body = NODE_BODY(node);
        body->menu_node = create_animated_selection_menu(initial_id);
        if (body->menu_node == NULL) {
            node->flags |= NODE_REMOVE;
            object_removal_flags |= OBJECT_REMOVE_PENDING;
            node = NULL;
        }
    }
    return node;
}
