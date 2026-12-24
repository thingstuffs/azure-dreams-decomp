#include "common.h"
#include "frontend/libcard/card_chooser.h"
#include "frontend/card/server_aliases.h"
#include "frontend/card/server_imports.h"
#include "frontend/card.h"
#include "shared/object_node_flags.h"
#include "shared/object_flags.h"

/* Release the devkit node's two allocations and flag its completion. */
void release_devkit_node_handles(ObjectNodeHeader *node) {
    CardChooserBody *menu;

    if (node == 0) {
        printf_8007C040(card_memory_assert_format, card_memory_assert_filename, 0x183);
        exit_8007BEF0(1);
    }
    menu = NODE_BODY(node);
    card_dev_flag_object_dirty(menu->backdrop);
    card_dev_flag_slot_dirty(menu->choices);
    node->flags |= NODE_REMOVE;
    card_ui_dirty_flags |= OBJECT_REMOVE_PENDING;
}
