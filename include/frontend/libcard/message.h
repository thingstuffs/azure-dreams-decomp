#ifndef FRONTEND_LIBCARD_MESSAGE_H
#define FRONTEND_LIBCARD_MESSAGE_H
#include "shared/sprite_part_command.h"
struct CardSaveImage;
/* Prototypes of the functions defined in src/frontend/libcard/message/. */

#include "common.h"
#include "shared/gpu_packets.h"
#include "shared/menu_display.h"
#include "frontend/libcard/message_dialog.h"
#include "frontend/card/save_image.h"

struct CardMessageDialogBody;
struct CardSaveMenuBody;
struct CardSlotMenuState;
struct CardHeadingDrawState;
struct CardSlotWindow;
struct ItemMenuPart;
struct CardCommandPanelBody;

/* Byte index sequences stop at their node limit; complete bounds are unestablished. */
extern u8 card_message_chain_indices[];
extern u8 card_slot_chain_indices[];

/* card_boot_center_message_dialog_display.c */
void card_boot_center_message_dialog_display(CardMessageDialogBody *dialog);

/* card_boot_close_dialog_when_response_clears.c */
void card_boot_close_dialog_when_response_clears(struct CardMessageDialogBody *dialog);

/* card_boot_create_slot_window.c */
struct ObjectNodeHeader *card_boot_create_slot_window(struct ObjectNodeHeader *parent_object, s32 object_index);

/* card_boot_layout_empty_slot_window.c */
void card_boot_layout_empty_slot_window(struct CardSlotWindow *window);

/* card_boot_link_message_display_entries.c */
struct ItemMenuPart *card_boot_link_message_display_entries(CardChoiceDisplayNode **entries);

/* card_boot_link_slot_window_entries.c */
struct ItemMenuPart *card_boot_link_slot_window_entries(CardChoiceDisplayNode **entries);

/* card_boot_measure_dialog_choice_word.c */
void card_boot_measure_dialog_choice_word(u8 *text, s32 word_index, s32 *offset_out, s32 *length_out, s32 *prior_chars_out);

/* card_boot_prepare_copy_destination_message.c */
void card_boot_prepare_copy_destination_message(struct CardSlotMenuState *menu);

/* card_boot_release_five_message_entries.c */
void card_boot_release_five_message_entries(CardMessageDialogBody *dialog);

/* card_boot_release_command_panel_text.c */
void card_boot_release_command_panel_text(struct CardCommandPanelBody *panel);

/* card_boot_stop_slot_window_updates.c */
void card_boot_stop_slot_window_updates(struct CardSlotWindow *window);

/* format_save_heading_text.c */
void format_save_heading_text(struct CardHeadingDrawState *heading);

/* card_boot_store_save_icon_clut_and_frames.c */
void card_boot_store_save_icon_clut_and_frames(struct CardSaveImage *save, s32 record_index);

/* release_save_heading_text.c */
void release_save_heading_text(struct CardHeadingDrawState *heading);

/* card_boot_update_save_slot_menu_input.c */
void card_boot_update_save_slot_menu_input(struct CardSaveMenuBody *menu);

/* Panel display records.  A panel copies the resident templates
 * display_block_defaults (one MenuDisplayBlock, copied as four words) and
 * display_vector_defaults (one DisplayPositionWords) into its own storage,
 * links them from a node, and then places the block on screen. */

/* The slot details panel stores a 12-byte setup command, four 24-byte
 * shaded commands and a 12-byte end command in its 0x78-byte buffer. */
typedef struct CardPanelBoundary {
    u8 id;
    u8 opcode;
    u8 pad_02[2];
    s16 command_value;
    s16 end;
    u8 pad_08[4];
} CardPanelBoundary;

typedef struct CardShadedPanelQuad {
    u8 id;
    u8 opcode;
    u8 pad_02[2];
    s32 color0;
    u8 pad_08[2];
    s8 half_width;
    s8 half_height;
    s32 color1;
    s32 color2;
    s32 color3;
} CardShadedPanelQuad;

typedef struct CardShadedPanelPackets {
    CardPanelBoundary begin;
    CardShadedPanelQuad quads[4];
    CardPanelBoundary end;
} CardShadedPanelPackets;

/* Display entries of the panel that shows the details of the selected slot; they share its position vector. */
typedef struct CardBootSlotDetailsEntry {
    CardMenuDisplayNode display;
    DisplayPositionWords *vector;
    s32 next;
} CardBootSlotDetailsEntry;

/* Body of card_rotated_grid_object. The heading holds its own display block
 * and vector. Its chain links the four window, seven text and ten icon entries. */
typedef struct CardBootSlotDetails {
    /* 0x000 */ struct ObjectNodeHeader *parent;
    /* 0x004 */ CardShadedPanelPackets panel_packets;
    /* 0x07C */ s32 selected_slot;
    /* 0x080 */ s32 mode;
    /* 0x084 */ SpritePartTexture text_buffers[7][32];
    /* 0xB04 */ MenuDisplayBlock heading_block;
    /* 0xB14 */ DisplayPositionWords heading_vector;
    /* 0xB20 */ DisplayPositionWords vector;
    /* 0xB2C */ CardChoiceDisplayNode heading;
    /* 0xB3C */ CardBootSlotDetailsEntry *pointers[21];
    /* 0xB90 */ CardBootSlotDetailsEntry nodes[21];
    /* 0xCE0 */ MenuDisplayBlock blocks[21];
} CardBootSlotDetails;

struct CardChoiceOwner;
struct CardSlotWindow;
void card_boot_initialize_slot_window_frame(CardChoiceDisplayNode *node, MenuDisplayBlock *primary, DisplayPositionWords *secondary, s32 slot_index);
void init_card_choice_templates(CardChoiceDisplayNode *node, MenuDisplayBlock *block, DisplayPositionWords *vector);
void init_card_choice_nodes(struct CardChoiceOwner *choice, s32 count);
void init_card_continue_nodes(struct CardCommandPanelBody *panel, s32 count);
void card_boot_init_slot_details_nodes(CardBootSlotDetails *panel, s32 count);
void init_card_continue_templates(CardChoiceDisplayNode *node, MenuDisplayBlock *block, DisplayPositionWords *vector);

extern RECT card_boot_save_icon_frame_rect;
extern CardMessageDialogBody card_boot_message_dialog_body;

extern CardSaveIconPalette card_boot_save_icon_palettes[];

void card_boot_position_dialog_selection_marker(CardMessageDialogBody *dialog, s32 column, s32 mode, s32 row, s32 row_value);

/* Linked copy of init_card_continue_templates. */
void func_800271C0(CardChoiceDisplayNode *entry, MenuDisplayBlock *block, DisplayPositionWords *vector);

#endif
