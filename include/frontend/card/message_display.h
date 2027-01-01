#ifndef FRONTEND_CARD_MESSAGE_DISPLAY_H
#define FRONTEND_CARD_MESSAGE_DISPLAY_H
#include "frontend/libcard/display_node.h"
#include "frontend/libcard/paired_choice.h"
#include "slus/display_commands.h"
/* The message object links six display nodes and initializes four text rows.
 * The six blocks end at +0x764, the size cleared when the dialog is reused. */
typedef struct CardDevDialogDisplay {
    s32 selection;
    u8 pad_04[4];
    s32 layout_index;
    s32 mode;
    s32 repeat_ticks;
    struct ObjectNodeHeader *owner;
    s32 width;
    s32 height;
    s32 *result_slot;
    CommandSlot command_buffer[16];
    u8 pad_E4[72];
    ColorCommand choice_highlight;
    u8 pad_138[12];
    u8 pad_144[0xF0];
    u8 text_buffers[4][0x108];
    MenuDisplayBlock template_block;
    StorageVector template_vector;
    DisplayPositionWords settings;
    MenuDisplayNode template_node;
    CardChoiceDisplayNode *entries[6];
    CardChoiceDisplayNode display_nodes[6];
    MenuDisplayBlock blocks[6];
} CardDevDialogDisplay;
struct ObjectPosition;
void init_card_dialog_layout_and_input(CardDevDialogDisplay *dialog, struct ObjectPosition *unused_position,
                                       MenuDisplayNode *unused_template);
void card_dev_initialize_message_dialog_layout(CardDevDialogDisplay *, struct ObjectNodeHeader *, s32, s32, s32 *);
#endif
