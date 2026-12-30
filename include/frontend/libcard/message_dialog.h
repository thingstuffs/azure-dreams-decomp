#ifndef FRONTEND_LIBCARD_MESSAGE_DIALOG_H
#define FRONTEND_LIBCARD_MESSAGE_DIALOG_H
#include "shared/sprite_part_command.h"
#include "shared/object_node.h"
#include "common.h"
#include "shared/menu_display.h"
#include "frontend/libcard/display_node.h"
#include "frontend/libcard/paired_choice.h"
#include "slus/display_commands.h"

/* Shared storage initialized by card_boot_create_or_reset_message_dialog for every message-dialog kind. The owner is
 * the node that gets NODE_TASK_DONE when a button closes this one, or a new dialog replaces it unless it was a progress
 * message. A question writes its answer to
 * *result; a progress message (mode 2) closes once *result is zero. */
typedef struct CardMessageDialogBody {
    s32 selected_choice;
    u8 pad_04[4];
    s32 entry_index;
    s32 mode;
    s32 repeat_delay;
    struct ObjectNodeHeader *owner;
    s32 width;
    s32 height;
    s32 *result;
    CommandSlot window_packets[16];
    ColorCommand marker_packet;
    u8 pad_F0[0x24];
    SpritePartTexture text_buffers[5][32];
    MenuDisplayBlock frame_block;
    StorageVector frame_vector;
    DisplayPositionWords vector;
    ItemMenuDisplayLinks display;
    CardChoiceDisplayNode *entries[7];
    CardChoiceDisplayNode nodes[7];
    MenuDisplayBlock blocks[7];
} CardMessageDialogBody;

/* The one message dialog; card_boot_message_dialog_body is its body under a name of its own. */
typedef struct CardMessageDialogNode {
    ObjectNodeHeader header;
    CardMessageDialogBody body;
} CardMessageDialogNode;
extern CardMessageDialogNode card_boot_message_dialog_node;
void *card_boot_build_message_window_packets(CommandSlot *buffer, CardMessageDialogBody *layout);
s32 card_boot_close_message_dialog(s32 flagLinkedRecord);
void card_boot_initialize_dialog_draw_nodes(CardMessageDialogBody *dialog, s32 node_count);
extern void card_boot_initialize_message_render_templates(ItemMenuDisplayLinks *entity, MenuDisplayBlock *block,
                                                          StorageVector *vector);

/* The boot dialog uses the same outline colour for both window sizes. */
#define BOOT_DIALOG_LINE_RGB 0x104058 /* Draw both outlines of the boot message window */

/* The mode field of a boot or devkit card dialog controls how it receives a response. */
enum CardDialogMode {
    CARD_DIALOG_NOTICE = 0, /* Show a notice without storing a choice */
    CARD_DIALOG_CONFIRM = 1, /* Let the player choose an answer and write it to the result slot */
    CARD_DIALOG_PROGRESS = 2, /* Wait for the operation to clear the result slot without accepting a choice */
};

#endif
