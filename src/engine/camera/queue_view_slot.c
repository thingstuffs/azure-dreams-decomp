#include "common.h"
#include "shared/game_work.h"
#include "engine/camera.h"

/* Queue slot 0 in slot 1 for selector zero, otherwise slot 2 in slot 3. Clear the active callback. */
void queue_view_slot(int slot_selector) {
    GameView *view = &g_game_work.view;

    if (slot_selector == CAMERA_PAIR_POSITION) {
        move_view_record(&view->slot[VIEW_SLOT_POSITION_QUEUED], &view->slot[VIEW_SLOT_POSITION]);
    } else {
        move_view_record(&view->slot[VIEW_SLOT_ROTATION_QUEUED], &view->slot[VIEW_SLOT_ROTATION]);
    }
}
