#include "common.h"
#include "frontend/libcard/card_chooser.h"
#include "frontend/card/server_aliases.h"
#include "frontend/card/server_imports.h"
#include "frontend/card.h"
#include "shared/object_node_flags.h"

extern const char card_memory_assert_format[], card_memory_assert_filename[];
/* Release the devkit node's two allocations and flag its completion. */
void release_devkit_node_handles(ObjectNodeHeader *node) {
    CardChooserBody *menu;

    if (node == 0) {
        printf_8007C040(card_memory_assert_format, card_memory_assert_filename, 0x183);
        exit_8007BEF0(1);
    }
    menu = NODE_BODY(node);
    card_dev_flag_object_dirty(menu->backdrop);
    assert_card_slot_and_set_high_bit(menu->choices);
    node->flags |= NODE_REMOVE;
    card_ui_dirty_flags |= 0x8000;
}
