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

/* dialog_choice_highlight.c */
void card_boot_measure_dialog_choice_word(u8 *text, s32 word_index, s32 *offset_out, s32 *length_out,
                                          s32 *prior_chars_out);

/* card_boot_check_copy_destination.c */
void card_boot_check_copy_destination(struct CardSlotMenuState *menu);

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
/* The four quads of a shaded panel, each with its colours, between two draw modes. */
typedef struct CardShadedPanelPackets {
    CommandSlot slots[10];
} CardShadedPanelPackets;

/* Body of card_boot_slot_details_object. The heading holds its own display block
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
    /* 0xB3C */ CardChoiceDisplayNode *pointers[21];
    /* 0xB90 */ CardChoiceDisplayNode nodes[21];
    /* 0xCE0 */ MenuDisplayBlock blocks[21];
} CardBootSlotDetails;

/* CardBootSlotDetails.pointers and CardDevSlotDetails.entries share the same display indices. */
enum CardDetailEntry {
    CARD_DETAIL_CENTER_TRIM = 0, /* Place the middle frame piece above the detail panel */
    CARD_DETAIL_RIGHT_TRIM = 1, /* Place the right frame piece above the detail panel */
    CARD_DETAIL_LEFT_TRIM = 2, /* Place the left frame piece above the detail panel */
    CARD_DETAIL_PANEL = 3, /* Draw the shaded panel behind the details */
    /* Start the text rows with the numbered save title or the first line of empty slot guidance */
    CARD_DETAIL_TITLE = 4,
    CARD_DETAIL_FIXED_TEXT = 5, /* Show the fixed line supplied with the panel */
    CARD_DETAIL_FLOOR = 6, /* Show the dungeon floor for a dungeon save */
    CARD_DETAIL_MONEY = 7, /* Show the money from the selected save */
    CARD_DETAIL_PLAY_TIME = 8, /* Show elapsed play time in hours, minutes and seconds */
    CARD_DETAIL_TOWER_COUNT = 9, /* Show how often the tower has been entered */
    CARD_DETAIL_FOOTER = 10, /* Show the building total on boot or the fixed footer on the devkit */
    CARD_DETAIL_FIRST_ICON = 11, /* Start the status icons selected by the bits of icon_flags */
};

/* CardBootSlotDetails.mode takes the selected command or the save destination mode. */
enum CardDetailMode {
    CARD_DETAILS_LOAD = 0, /* Use the default empty slot text while choosing a game to load */
    CARD_DETAILS_COPY = 1, /* Show copy guidance and check whether there is a source save */
    CARD_DETAILS_DELETE = 2, /* Use the default empty slot text while choosing a save to delete */
    CARD_DETAILS_SAVE = 3, /* Show the free space or low space message for a save destination */
};

typedef struct CardBootSlotDetailsNode {
    ObjectNodeHeader header;
    CardBootSlotDetails body;
} CardBootSlotDetailsNode;
extern CardBootSlotDetailsNode card_boot_slot_details_object;

struct CardChoiceOwner;
struct CardSlotWindow;
void card_boot_initialize_slot_window_frame(CardChoiceDisplayNode *node, MenuDisplayBlock *block,
                                            DisplayPositionWords *vector, s32 slot_index);
void init_card_choice_templates(CardChoiceDisplayNode *node, MenuDisplayBlock *block, DisplayPositionWords *vector);
void init_card_choice_nodes(struct CardChoiceOwner *choice, s32 count);
void init_card_continue_nodes(struct CardCommandPanelBody *panel, s32 count);
void card_boot_init_slot_details_nodes(CardBootSlotDetails *panel, s32 count);
void init_card_continue_templates(CardChoiceDisplayNode *node, MenuDisplayBlock *block, DisplayPositionWords *vector);

extern RECT card_boot_save_icon_frame_rect;
extern CardMessageDialogBody card_boot_message_dialog_body;

extern CardSaveIconPalette card_boot_save_icon_palettes[];

void card_boot_position_dialog_selection_marker(CardMessageDialogBody *dialog, s32 byte_offset, s32 word_length,
                                                s32 row, s32 prior_chars);

/* Linked copy of init_card_continue_templates. */
void func_800271C0(CardChoiceDisplayNode *entry, MenuDisplayBlock *block, DisplayPositionWords *vector);

/* The saved money line uses the same field width in both detail panels. */
#define CARD_MONEY_DIGITS 0xA /* Pad the money field on the left with spaces before converting its digits */

/* CardShadedPanelPackets uses two vertex colours in each quadrant. */
enum CardPanelColor {
    CARD_PANEL_DARK_RGB = 0x8C9C9C, /* Shade the last vertex of each quadrant more darkly */
    CARD_PANEL_MAIN_RGB = 0x9CBCBC, /* Give the first three vertices of each quadrant the same colour */
};

/* CardShadedPanelPackets contains one shaded quad for each quadrant. */
#define CARD_PANEL_QUADS 4 /* Build four half-width, half-height quads between the draw mode commands */

/* The detail panels use matching text_buffers indices for their seven lines of glyphs. */
enum CardDetailTextBuffer {
    CARD_TEXT_TITLE = 0, /* Store the numbered title or the first line of empty slot guidance */
    CARD_TEXT_FIXED = 1, /* Store the fixed text or the second line of guidance */
    CARD_TEXT_FLOOR = 2, /* Store the dungeon floor or the last line of low space guidance */
    CARD_TEXT_MONEY = 3, /* Store the money digits */
    CARD_TEXT_PLAY_TIME = 4, /* Store the formatted play time */
    CARD_TEXT_TOWER_COUNT = 5, /* Store the tower visit count */
    CARD_TEXT_FOOTER = 6, /* Store the building total or the devkit footer */
};

#endif
