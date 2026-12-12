#ifndef FRONTEND_LIBCARD_SAVE_MENU_H
#define FRONTEND_LIBCARD_SAVE_MENU_H

#include "common.h"
#include "frontend/libcard/slot_menu.h"

/* Observed save-menu body prefix. The callback itself belongs to the
 * ObjectNodeHeader preceding this body, not to any of these members. */
typedef struct CardSaveMenuBody {
    void *backdrop;
    struct ObjectNodeHeader *surface;
    struct ObjectNodeHeader *heading;
    struct ObjectNodeHeader *slots[5];
    struct ObjectNodeHeader *request;
    s32 mode;
    s32 state;
    s32 selection;
    s32 repeat_ticks;
    void (*saved_callback)(struct CardSaveMenuBody *menu);
    s32 overwrite_answer;
    s32 countdown;
    s32 progress_dialog_active;
} CardSaveMenuBody;

/* Common saved-callback projection for generic card-menu restoration.
 * Only this field is shared; the rest of each body keeps its own type. */

#endif
