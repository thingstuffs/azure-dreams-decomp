#ifndef FRONTEND_CARD_SAVE_OPERATION_H
#define FRONTEND_CARD_SAVE_OPERATION_H
#include "common.h"
#include "shared/object_node.h"
#include "frontend/card/save_slot.h"
#include "frontend/card/command_panel.h"

struct CardSaveOperationBody;
typedef void (*CardSaveCallback)(struct CardSaveOperationBody *menu);

/* The option handler advances the selection modulo four and the
 * dispatcher copies all four callbacks before invoking one. */
typedef struct CardSaveOptionTable {
    CardSaveCallback entries[CARD_OPTION_COUNT];
} CardSaveOptionTable;

extern CardSaveOptionTable card_dev_save_option_callbacks;

/* Input and operation callbacks share this body on the devkit screen for loading, copying and deleting saves. */
typedef struct CardSaveOperationBody {
    struct ObjectNodeHeader *background;
    struct CardDevSlotWindow *windows[CARD_SLOT_COUNT];
    struct ObjectNodeHeader *options;
    struct ObjectNodeHeader *information;
    struct ObjectNodeHeader *request;
    s32 window_index;
    s32 entry_index;
    s32 saved_entry_index;
    s32 repeat_ticks;
    CardSaveCallback completion_callback;
    s32 dialog_answer;
    s32 countdown;
    s32 progress_dialog_active;
    s32 option_index;
    s32 slot_mode;
} CardSaveOperationBody;

/* CardSaveOperationBody.slot_mode and its boot counterpart slot_focus select the active cursor. */
enum CardMenuFocus {
    CARD_FOCUS_OPTIONS = 0, /* Move the option cursor and let confirm enter the slot list */
    CARD_FOCUS_SLOTS = 1, /* The pad moves between slots, and confirm runs the chosen command */
};

typedef struct CardSaveScreenState {
    ObjectNodeHeader node;
    CardSaveOperationBody body;
} CardSaveScreenState;

#endif
