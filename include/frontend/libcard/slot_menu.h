#ifndef FRONTEND_LIBCARD_SLOT_MENU_H
#define FRONTEND_LIBCARD_SLOT_MENU_H
#include "common.h"
#include "frontend/libcard/menu_callbacks.h"
#include "frontend/card/save_slot.h"
typedef struct CardSlotMenuState {
    struct ObjectNodeHeader *backdrop;
    struct ObjectNodeHeader *slots[CARD_SLOT_COUNT];
    struct ObjectNodeHeader *command_panel;
    struct ObjectNodeHeader *slot_details;
    struct ObjectNodeHeader *request;
    s32 window_index;
    s32 selected_slot;
    s32 copy_source_slot;
    s32 repeat_ticks;
    card_boot_menu_action_fn saved_callback;
    s32 dialog_response;
    s32 countdown;
    s32 progress_dialog_active;
    s32 selected_command; /* +0x44: command row cursor, wrapped over three commands by card_boot_handle_slot_selection_input; indexes the card_boot_dispatch_selected_menu_action table */
    s32 slot_focus;
    s32 unk_4C;
} CardSlotMenuState;

#endif
