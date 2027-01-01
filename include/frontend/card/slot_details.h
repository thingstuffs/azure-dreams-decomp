#ifndef FRONTEND_CARD_SLOT_DETAILS_H
#define FRONTEND_CARD_SLOT_DETAILS_H

#include "frontend/libcard/message.h"

#include "frontend/card/server_menu.h"
#include "shared/object_node.h"

/* The card information constructor clears this 0xDFC-byte body. Its display table has 21 entries: four for the
 * frame, seven texts and ten icons. */
typedef struct CardDevSlotDetails {
    ObjectNodeHeader *owner;
    CardShadedPanelPackets border_packets;
    s32 selected_slot;
    u8 text_buffers[7][0x108];
    u8 pad_7B8[0x318];
    MenuDisplayBlock template_block;
    StorageVector template_vector;
    s32 settings[3];
    MenuDisplayNode template_node;
    CardDevMenuEntry *entries[21];
    CardDevMenuEntry nodes[21];
    MenuDisplayBlock blocks[21];
} CardDevSlotDetails;

/* The panel constructor links the template node before clearing the update callback. */
typedef struct CardDevInfoNode {
    u8 pad_00[0xC];
    MenuDisplayNode *template_node;
    void (*update_callback)();
    u8 pad_14[0xA];
    u16 flags;
} CardDevInfoNode;

extern CardDevInfoNode card_dev_info_object;

void init_menu_primitive_entries(CardDevSlotDetails *panel, s32 count);
void card_dev_init_slot_details_frame(CardDevSlotDetails *panel);
void init_menu_primitive_settings(MenuDisplayNode *node, MenuDisplayBlock *primitive, StorageVector *settings);
/* MAIN and TOWN link the same 21 entries in card_info_panel_draw_order. */
MenuDisplayNode *card_info_bind_template(CardDevMenuEntry **entries);
MenuDisplayNode *link_card_info_panel_entries(CardDevMenuEntry **entries);

typedef struct {
    s32 word;
    s8 byte;
} CardSaveCountPrompt;

extern CardSaveCountPrompt card_dev_remaining_saves_lead_message;

void card_dev_clear_slot_detail_draw_commands(CardDevSlotDetails *details);

extern struct CardChooser card_slot_screen_effect_node;

extern u8 card_dev_slot_details_piece_0_parts[];

extern u8 card_dev_slot_details_piece_1_parts[];

extern u8 card_dev_slot_details_piece_2_parts[];
void card_dev_initialize_slot_details(struct CardDevSlotDetails *panel, struct ObjectNodeHeader *owner);
/* The MAIN and TOWN copies store the owning node of the slot details panel. */
void card_info_set_word(CardDevSlotDetails *panel, ObjectNodeHeader *owner);
void write_value_through_pointer(CardDevSlotDetails *panel, ObjectNodeHeader *owner);

#endif
