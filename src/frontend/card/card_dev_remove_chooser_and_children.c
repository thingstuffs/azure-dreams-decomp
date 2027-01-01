#include "common.h"
#include "frontend/libcard/card_chooser.h"
#include "frontend/card.h"
#include "town/devkit.h"
#include "frontend/card/server_imports.h"
#include "frontend/card/server_aliases.h"
#include "shared/object_flags.h"
#include "shared/object_node_flags.h"

/* Mark the card chooser, its backdrop and its choices for removal and set the global removal bit. */
void card_dev_remove_chooser_and_children(ObjectNodeHeader *node) {
    CardChooserBody *menu;
    u16 object_flags;
    s32 global_flags;

    if (node == NULL) {
        card_server_printf(card_memory_assert_format, card_memory_assert_filename, 0x183);
        card_server_exit(1);
    }

    menu = NODE_BODY(node);
    card_dev_mark_node_for_removal(menu->backdrop);
    card_dev_mark_required_node_for_removal(menu->choices);

    object_flags = node->flags;
    global_flags = card_ui_dirty_flags;
    object_flags |= NODE_REMOVE;
    global_flags |= OBJECT_REMOVE_PENDING;
    node->flags = object_flags;
    card_ui_dirty_flags = global_flags;
}
