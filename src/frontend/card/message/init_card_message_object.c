#include "frontend/card.h"
#include "frontend/card/message.h"
#include "main/data.h"
#include "frontend/card/server_imports.h"
#include "shared/object_node.h"
#include "frontend/card/message_display.h"
#include "frontend/libcard.h"

s32 forward_target(CardChoiceDisplayNode **entries);
/* The initializer branch loads the dialog root into a1 before this call. */
s32 process_global();

/* Initializes or retrieves the memory card message object. */
u8 *init_card_message_object(struct ObjectNodeHeader *message_param_1, s32 message_param_2, s32 message_param_3, s32 *result_slot)
{
    s32 result;
    CardDevDialogDisplay *store_base;
    u8 *root = card_message_object;
    CardDevDialogDisplay *child = NODE_BODY(card_message_object);

    if (func_80047FD8(root) == 0) {
        root = func_8003C714(0, root, 0x1E1);
        if (root == 0) {
            printf_8007C040(card_message_assert_format, card_message_assert_filename, 0x299);
            exit_8007BEF0(1);
        }
        func_80040560(root, card_dev_render_panel_hierarchy);
    } else {
        process_global(*(s32 *)0x80409534 != 2, root);
        card_message_object_flags &= 0x7FFF;
        bzero_8007BFE0(child, 0x764);
    }

    init_menu_entry_pointers(child, 6);
    /* The root node has no sprite part: its sprite slot carries the dialog's template display node, which the
     * update dispatch passes to the node's callback as its third (sprite) argument. */
    ((ObjectNodeHeader *)root)->sprite = (struct SpriteFrameState *)&child->template_node;
    result = forward_target(child->entries);
    store_base = child;
    store_base->template_node.next = result;
    card_dev_initialize_message_dialog_layout(store_base, message_param_1, message_param_2, message_param_3, result_slot);
    ((ObjectNodeHeader *)root)->update_callback = D_80402F04;
    return root;
}
