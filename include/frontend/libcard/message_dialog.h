#ifndef FRONTEND_LIBCARD_MESSAGE_DIALOG_H
#define FRONTEND_LIBCARD_MESSAGE_DIALOG_H
#include "common.h"
#include "shared/menu_display.h"
#include "frontend/libcard/display_node.h"
/* Each inline dialog node supplies its display prefix to the seven-entry table.
 * build_reverse_indexed_chain writes the previous head at +0x0C. */
typedef struct CardMessageDisplayNode {
    CardMenuDisplayNode display;
    DisplayPositionWords *vector;
    struct CardMessageDisplayNode *next;
} CardMessageDisplayNode;

/* Shared storage initialized by card_boot_create_or_reset_message_dialog for
 * every message-dialog kind. The owner is a node header; the result is a
 * status word that the input handler writes through. */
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
    u8 window_packets[0xC0];
    u8 marker_packet[0x30];
    u8 text_buffers[5][0x180];
    MenuDisplayBlock frame_block;
    DisplayPositionWords frame_vector;
    DisplayPositionWords vector;
    u8 display_data[0xC];
    struct S_800491F4 *chain;
    CardMenuDisplayNode *entries[7];
    CardMessageDisplayNode nodes[7];
    MenuDisplayBlock blocks[7];
} CardMessageDialogBody;
void *card_boot_build_message_window_packets(void *buffer, CardMessageDialogBody *layout);
s32 card_boot_close_message_dialog(s32 flagLinkedRecord);
void card_boot_initialize_dialog_draw_nodes(CardMessageDialogBody *entity, s32 node_count);
extern void card_boot_initialize_message_render_templates(MenuDisplayNode *entity, MenuDisplayBlock *primary_data, DisplayPositionWords *secondary_data);
#endif
