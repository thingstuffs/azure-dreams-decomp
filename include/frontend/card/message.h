#ifndef FRONTEND_CARD_MESSAGE_H
#define FRONTEND_CARD_MESSAGE_H
/* Prototypes of the functions defined in src/frontend/card/message/. */

#include "common.h"
#include "slus/display_commands.h"

union CommandSlot;
struct CardDevDialogDisplay;
struct ObjectNodeHeader;

/* Four pointers to encoded text in each devkit card layout row. */
extern u8 *card_layout_text_items[][4];

/* card_boot_build_four_layout_command_groups.c */
union CommandSlot *card_dev_build_message_window_packets(union CommandSlot *buffer,
                                                         struct CardDevDialogDisplay *layout);

/* card_boot_handle_menu_actions_and_repeat.c */
void card_dev_handle_message_dialog_input(struct CardDevDialogDisplay *menu);

/* card_boot_position_four_display_items.c */
void card_dev_position_dialog_text(struct CardDevDialogDisplay *dialog);

/* card_dev_show_no_saved_game_notice.c */
void card_dev_show_no_saved_game_notice(struct ObjectNodeHeader *owner);

/* init_card_message_object.c */
struct ObjectNodeHeader *init_card_message_object(struct ObjectNodeHeader *owner, s32 layout_index, s32 mode,
                                                  s32 *result_slot);

/* store_first_coord.c */
void card_dev_position_dialog_selection_marker(struct CardDevDialogDisplay *dialog, s32 byte_offset, s32 glyph_count,
                                               s32 row, s32 first_glyph);

#endif
