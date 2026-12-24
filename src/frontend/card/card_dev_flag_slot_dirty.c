#include "common.h"
#include "shared/object_node.h"
#include "frontend/card/slot_assert_bytes.h"
#include "frontend/card.h"
#include "frontend/card/server_aliases.h"
#include "frontend/card/server_imports.h"
#include "shared/object_node_flags.h"
#include "shared/object_flags.h"





/* Asserts a valid card slot and sets its local and global status flags. */
void card_dev_flag_slot_dirty(ObjectNodeHeader *slot) {
    if (slot == 0) {
        printf_8007C040(card_slot_assert_format, card_slot_filename, 0x14B);
        exit_8007BEF0(1);
    }
    slot->flags |= NODE_REMOVE;
    card_ui_dirty_flags |= OBJECT_REMOVE_PENDING;
}
