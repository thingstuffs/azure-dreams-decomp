#ifndef FRONTEND_LIBCARD_SAVE_MENU_H
#define FRONTEND_LIBCARD_SAVE_MENU_H

#include "common.h"
#include "frontend/libcard/slot_menu.h"
#include "frontend/card/save_slot.h"

/* Observed save-menu body prefix. The callback itself belongs to the
 * ObjectNodeHeader preceding this body, not to any of these members. */
typedef struct CardSaveMenuBody {
    struct ObjectNodeHeader *backdrop;
    struct ObjectNodeHeader *slot_details;
    struct ObjectNodeHeader *heading;
    struct ObjectNodeHeader *slots[CARD_SLOT_COUNT];
    struct ObjectNodeHeader *request;
    s32 mode;
    s32 window_index;
    s32 selection;
    s32 repeat_ticks;
    void (*saved_callback)(struct CardSaveMenuBody *menu);
    s32 overwrite_answer;
    s32 countdown;
    s32 progress_dialog_active;
} CardSaveMenuBody;

#endif
