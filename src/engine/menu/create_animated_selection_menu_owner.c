#include "shared/object_node.h"
#include "common.h"
#include "shared/object_flags.h"

#include "engine/menu.h"

/* Creates a callback node and initializes its result, marking failure if initialization fails. */
ObjectNodeHeader *create_animated_selection_menu_owner(ObjectNodeHeader *actor, s32 initial_id)
{
    ObjectNodeHeader *node = allocate_flagged_object_node(0);
    ObjectNodeHeader *result;
    AnimatedSelectionMenuOwnerBody *body;
    s32 global_flags;
    u8 *global_page;
    ObjectFlagBlock *flags;

    if (node != 0) {
        node->update_callback = handle_animated_selection_menu_cancel;
        body = NODE_BODY(node);
        result = (body->result = create_animated_selection_menu(initial_id));
        if (result == 0) {
            do {
                node->flags |= NODE_REMOVE;
            } while (0);
            global_flags = object_flag_block.flags;
            node = 0;
            global_flags |= OBJECT_REMOVE_PENDING;
            /* BYTES: Naming the global flags changes the menu removal sequence. */
            global_page = (u8 *)0x80080000;
            flags = (ObjectFlagBlock *)(global_page + 0x14A0);
            flags->flags = global_flags;
        }
    }
    return node;
}
