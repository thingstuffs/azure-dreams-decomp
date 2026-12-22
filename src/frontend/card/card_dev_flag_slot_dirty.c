#include "common.h"
#include "shared/object_node.h"
#include "frontend/card/slot_assert_bytes.h"
#include "frontend/card.h"
#include "frontend/card/server_aliases.h"
#include "frontend/card/server_imports.h"
#include "shared/object_node_flags.h"





/* Asserts a valid card slot and sets its local and global status flags. */
void card_dev_flag_slot_dirty(ObjectNodeHeader *slot) {
    u16 slot_flags;
    s32 global_flags;
    if (slot == 0) {
        printf_8007C040(card_slot_assert_format, card_slot_filename, 0x14B);
        exit_8007BEF0(1);
    }
    slot_flags = slot->flags;
    global_flags = card_ui_dirty_flags;
    slot_flags |= NODE_REMOVE;
    global_flags |= 0x8000;
    slot->flags = slot_flags;
    card_ui_dirty_flags = global_flags;
}
