#include "common.h"
#include "shared/game_work.h"
#include "engine/camera.h"

/* Moves the selected dispatch table slot to its destination slot. */
void queue_view_slot(int slot_selector)
{
    GameView *view = &g_game_work.view;

    if (slot_selector == 0) {
        move_view_record(&view->slot[1], &view->slot[0]);
    } else {
        move_view_record(&view->slot[3], &view->slot[2]);
    }
}
