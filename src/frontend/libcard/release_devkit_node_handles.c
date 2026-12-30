#include "common.h"
#include "frontend/libcard/card_chooser.h"
#include "frontend/card/server_aliases.h"
#include "frontend/card/server_imports.h"
#include "frontend/card.h"
#include "shared/object_node_flags.h"
#include "shared/object_flags.h"

/* Close the card chooser: mark its backdrop, its choices menu and its own node for removal; assert that the node is
 * not null. */
void release_devkit_node_handles(ObjectNodeHeader *node) {
    CardChooserBody *menu;

    if (node == NULL) {
        card_server_printf(card_memory_assert_format, card_memory_assert_filename, 0x183);
        card_server_exit(1);
    }
    menu = NODE_BODY(node);
    card_dev_mark_node_for_removal(menu->backdrop);
    card_dev_mark_required_node_for_removal(menu->choices);
    node->flags |= NODE_REMOVE;
    card_ui_dirty_flags |= OBJECT_REMOVE_PENDING;
}
