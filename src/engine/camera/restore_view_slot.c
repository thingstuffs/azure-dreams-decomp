#include "common.h"
#include "shared/game_work.h"
#include "engine/camera.h"

/* Moves view slot 1 back into slot 0 (record_selector 0), else slot 3 into slot 2, and clears the source's callback. */
void restore_view_slot(s32 record_selector) {
    GameView *view = &g_game_work.view;
    ViewSlot *dst;
    ViewSlot *src;

    if (record_selector == CAMERA_PAIR_POSITION) {
        dst = &view->slot[VIEW_SLOT_POSITION];
        src = &view->slot[VIEW_SLOT_POSITION_QUEUED];
    } else {
        dst = &view->slot[VIEW_SLOT_ROTATION];
        src = &view->slot[VIEW_SLOT_ROTATION_QUEUED];
    }
    move_view_record(dst, src);
}
