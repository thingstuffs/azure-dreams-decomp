#ifndef FRONTEND_CARD_MENU_H
#define FRONTEND_CARD_MENU_H
/* Prototypes of the functions defined in src/frontend/card/menu/. */

#include "common.h"
#include "frontend/libcard/card_chooser.h"

/* card_dev_open_selected_request_menu.c */
void card_dev_open_selected_request_menu(CardChooserBody *menu);

/* card_dev_update_card_chooser_input.c */
void card_dev_update_card_chooser_input(CardChooserBody *menu);

/* card_dev_handle_format_answer.c */
void card_dev_handle_format_answer(CardChooserBody *chooser);

/* card_dev_format_card_with_retry.c */
void card_dev_format_card_with_retry(CardChooserBody *chooser);

/* card_dev_poll_card_chooser_status.c */
void card_dev_poll_card_chooser_status(CardChooserBody *chooser);

/* card_dev_wait_before_formatting_card.c */
void card_dev_wait_before_formatting_card(CardChooserBody *chooser);

/* card_dev_open_format_confirmation_dialog.c */
void card_dev_open_format_confirmation_dialog(CardChooserBody *menu);

/* card_dev_open_no_memory_card_dialog.c */
void card_dev_open_no_memory_card_dialog(CardChooserBody *menu);

/* card_dev_open_damaged_card_dialog.c */
void card_dev_open_damaged_card_dialog(CardChooserBody *menu);

#endif
