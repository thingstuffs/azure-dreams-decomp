#include "common.h"
#include "shared/object_node.h"
#include "frontend/card/slot_assert_bytes.h"
#include "frontend/card.h"
#include "frontend/card/server_aliases.h"
#include "frontend/card/server_imports.h"
#include "shared/object_node_flags.h"
#include "shared/object_flags.h"





/* Marks the given node for removal and sets OBJECT_REMOVE_PENDING; asserts that the node is not null. */
void card_dev_mark_required_node_for_removal(ObjectNodeHeader *slot) {
    if (slot == 0) {
        card_server_printf(card_slot_assert_format, card_slot_filename, 0x14B);
        card_server_exit(1);
    }
    slot->flags |= NODE_REMOVE;
    card_ui_dirty_flags |= OBJECT_REMOVE_PENDING;
}
