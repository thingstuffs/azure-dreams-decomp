#ifndef FRONTEND_CARD_SAVE_OPERATION_H
#define FRONTEND_CARD_SAVE_OPERATION_H
#include "common.h"
#include "shared/object_node.h"

struct CardSaveOperationBody;
typedef void (*CardSaveCallback)(struct CardSaveOperationBody *menu);

/* The option handler advances the selection modulo four and the
 * dispatcher copies all four callbacks before invoking one. */
typedef struct CardSaveOptionTable {
    CardSaveCallback entries[4];
} CardSaveOptionTable;

extern CardSaveOptionTable card_dev_save_option_callbacks;

/* Devkit save-screen body shared by the input and operation callbacks. */
typedef struct CardSaveOperationBody {
    struct ObjectNodeHeader *background;
    struct CardDevSlotWindow *windows[5];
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

typedef struct CardSaveScreenState {
    ObjectNodeHeader node;
    CardSaveOperationBody body;
} CardSaveScreenState;

#endif
