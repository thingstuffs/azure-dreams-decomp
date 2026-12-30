#ifndef FRONTEND_CARD_SAVE_H
#define FRONTEND_CARD_SAVE_H
/* The devkit's screen that loads, copies and deletes saves: set-up, input and operation callbacks. */

#include "common.h"

struct ObjectNodeHeader;
struct S_func_804061C4_0;
struct CardSaveOperationBody;

/* card_dev_create_load_and_manage_screen.c */
struct CardSaveScreenState;
struct ObjectNodeHeader;
struct CardSaveScreenState *card_dev_create_load_and_manage_screen(struct ObjectNodeHeader *request);

/* card_dev_check_copy_destination.c */
void card_dev_check_copy_destination(struct CardSaveOperationBody *base);

/* card_devkit_build_save_slot_windows.c */
void card_devkit_build_save_slot_windows(struct CardSaveOperationBody *base);

/* card_devkit_refresh_save_slot_pair_highlights.c */
void card_devkit_refresh_save_slot_pair_highlights(struct CardSaveOperationBody *menu);

/* card_devkit_refresh_save_slot_selection.c */
void card_devkit_refresh_save_slot_selection(struct CardSaveOperationBody *menu);

/* card_dev_load_selected_save.c */
void card_dev_load_selected_save(struct CardSaveOperationBody *operation);

struct S_8001EC4C_0;

/* card_dev_handle_load_and_manage_input.c */
void card_dev_handle_load_and_manage_input(struct CardSaveOperationBody *menu);

/* refresh_save_slot_selection_and_resume_menu_input.c */
void refresh_save_slot_selection_and_resume_menu_input(struct CardSaveOperationBody *menu);

/* card_dev_handle_delete_answer.c */
void card_dev_handle_delete_answer(struct CardSaveOperationBody *menu);

/* copy_save_between_slots_and_refresh.c */
void copy_save_between_slots_and_refresh(struct CardSaveOperationBody *menu);

/* card_dev_select_copy_source.c */
void card_dev_select_copy_source(struct CardSaveOperationBody *menu);

#endif
