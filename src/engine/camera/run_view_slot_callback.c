#include "common.h"
#include "shared/game_work.h"
#include "engine/camera.h"

/* Wait for a callback while polling is enabled, then invoke it with the data following its slot. */
void run_view_slot_callback(ViewSlot *active, ViewSlot *queued, s32 slot_selector)
{
    void (*callback)(void *);

    while (1) {
        callback = active->callback;
        if (callback != 0) {
            callback(&active->unk_04);
            return;
        }
        if (queued->callback == 0) {
            break;
        }
        restore_view_slot(slot_selector);
    }
}
