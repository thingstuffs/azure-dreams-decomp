#include "frontend/card.h"
#include "frontend/card/message.h"
#include "main/data.h"
#include "frontend/card/server_imports.h"
#include "shared/object_node.h"
#include "frontend/card/message_display.h"
#include "frontend/libcard.h"
#include "frontend/card/server_aliases.h"

/* Opens the memory card message dialog with the given message and mode for the owner, closing one already open first.
 * Returns its node. */
ObjectNodeHeader *init_card_message_object(struct ObjectNodeHeader *owner, s32 layout_index, s32 mode,
                                           s32 *result_slot) {
    ObjectNodeHeader *root = card_message_object;
    CardDevDialogDisplay *dialog = NODE_BODY(card_message_object);

    if (card_server_find_active_list_node(root) == 0) {
        root = card_server_initialize_scene_object_in_buffer(0, root, 0x1E1);
        if (root == NULL) {
            card_server_printf(card_message_assert_format, card_message_assert_filename, 0x299);
            card_server_exit(1);
        }
        card_server_register_node(root, card_dev_render_panel_hierarchy);
    } else {
        close_card_message_and_return_selection(card_message_object_mode != CARD_DIALOG_PROGRESS);
        card_message_object_flags &= ~NODE_REMOVE;
        card_server_bzero(dialog, 0x764);
    }

    init_menu_entry_pointers(dialog, 6);
    /* The root node has no sprite part: its sprite slot carries the dialog's template display node, which the
     * update dispatch passes to the node's callback as its third (sprite) argument. */
    root->sprite = (struct SpriteFrameState *)&dialog->template_node;
    dialog->template_node.next = bind_dialog_template(dialog->entries);
    card_dev_initialize_message_dialog_layout(dialog, owner, layout_index, mode, result_slot);
    root->update_callback = init_card_dialog_layout_and_input;
    return root;
}
