#include "common.h"
#include "shared/game_work.h"
#include "engine/camera.h"

/* Runs the active view slot's callback, first restoring a queued one if the slot is empty. Does nothing if both are
 * empty. */
void run_view_slot_callback(ViewSlot *active, ViewSlot *queued, s32 slot_selector) {
    void (*callback)(ViewSlotWork *work);

    while (1) {
        callback = active->callback;
        if (callback != NULL) {
            callback(&active->work.tracking);
            return;
        }
        if (queued->callback == NULL) {
            break;
        }
        restore_view_slot(slot_selector);
    }
}
