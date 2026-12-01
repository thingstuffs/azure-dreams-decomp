#ifndef FRONTEND_LIBCARD_INTERFACES_H
#define FRONTEND_LIBCARD_INTERFACES_H
#include "shared/object_node.h"
#include "frontend/libcard/save_menu.h"
struct CardChoiceOwner;
struct CardSlotMenuState;
struct CardMessageDialogBody;
struct CardSaveHeadingDisplayPrefix;

#include "common.h"
#include "frontend/libcard/card_chooser.h"
#include "frontend/libcard/command_panel.h"
struct Object_800128C8;

/* MAIN frontend contracts. Context pointers retain their existing opaque views. */
void card_boot_bind_save_heading(struct CardSaveHeadingDisplayPrefix *record);
void card_boot_handle_overwrite_answer(struct CardSaveMenuBody *menu);
void card_boot_initialize_paired_choice_layout(struct CardChoiceOwner *state);
void func_80023730(void *sprite, void *data, void *context);
void card_boot_layout_five_entry_list(struct CardMessageDialogBody *context);
void card_boot_position_dialog_selection_marker(struct CardMessageDialogBody *context, s32 column, s32 mode, s32 row, s32 row_value);
void card_boot_refresh_paired_choice_labels(struct CardChoiceOwner *state);
void card_boot_resume_menu_after_slot_refresh(struct CardSlotMenuState *menu);
void card_boot_wait_before_copying_slot(void *record_data);

#endif
