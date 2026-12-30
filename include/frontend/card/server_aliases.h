#ifndef FRONTEND_CARD_SERVER_ALIASES_H
#define FRONTEND_CARD_SERVER_ALIASES_H
/* Devkit memory-card server declarations include named functions and aliases. Some comments give the server call
 * address or link an alias to its function. Some names carry the address themselves. The prefix card_server_ marks
 * a routine of the server whose plain name belongs to its copy in the main executable. */
#include "common.h"
#include "frontend/card/service/selected_channel_data.h"
struct ObjectNodeHeader;
struct CardDevMenu4;

/* at 0x8040325C */
void initialize_card_message_object_with_code_0xb(void *object);


struct CardDevDialogDisplay;

/* Server functions at their true addresses. */
s32 card_server_card_boot_take_hardware_status(void); /* 0x8040153C, hardware-status poll */
struct CardSaveOperationBody;
void card_dev_poll_save_result_and_resume_menu_input(struct CardSaveOperationBody *record_data);
void func_80405A64(void *record_data);   /* second name of card_dev_poll_save_result_and_resume_menu_input, which the save slot callbacks install. */
void card_dev_enter_copying_progress(void *record_data);
/* Called on Circle in the devkit load and management menu when slot_mode is zero. */
void card_dev_set_save_menu_slot_mode(void *menu);
void card_dev_enter_saving_progress(void *record_data);
void card_dev_enter_overwrite_confirmation(void *record_data);
void install_pending_load_completion_callback(void *record_data);
void card_dev_enter_overwrite_space_advice(void *record_data);
void card_dev_enter_card_space_advice(void *record_data);
void card_dev_refresh_info_object(void *part);
void card_dev_refresh_sme_object(void *part);
struct CardDevSlotWindow;
void card_dev_refresh_slot_window(struct CardDevSlotWindow *window);
struct CardDevSaveDestinationNode;
void card_dev_prepare_save_heading_layout(struct CardDevMenu4 *state, struct CardDevSaveDestinationNode *owner); /* the server copy of prepare_save_heading_layout */

/* The save destination screen sets the pending removal bit in this shared word when releasing its nodes. */
extern s32 card_ui_dirty_flags;

#endif
