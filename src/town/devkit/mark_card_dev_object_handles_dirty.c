#include "common.h"
#include "frontend/libcard/card_chooser.h"
#include "frontend/card.h"
#include "town/devkit.h"
#include "frontend/card/server_imports.h"
#include "frontend/card/server_aliases.h"
#include "shared/object_node_flags.h"

extern const char card_memory_assert_format[];
extern const char card_memory_assert_filename[];

/* Processes the object's two handles and sets the object and global high-bit flags. */
void mark_card_dev_object_handles_dirty(ObjectNodeHeader *node) {
    CardChooserBody *menu;
    u16 object_flags;
    s32 global_flags;

    if (node == 0) {
        printf_8007C040(card_memory_assert_format, card_memory_assert_filename, 0x183);
        exit_8007BEF0(1);
    }

    menu = NODE_BODY(node);
    card_dev_flag_object_dirty(menu->backdrop);
    assert_card_slot_and_set_high_bit(menu->choices);

    object_flags = node->flags;
    global_flags = card_ui_dirty_flags;
    object_flags |= NODE_REMOVE;
    global_flags |= 0x8000;
    node->flags = object_flags;
    card_ui_dirty_flags = global_flags;
}
