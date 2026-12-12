#include "common.h"
#include "shared/game_work.h"
#include "engine/camera.h"

/* Moves the selected 0x44-byte dispatch record back to its callback slot and clears the source callback. */
void restore_view_slot(s32 record_selector)
{
    GameView *view = &g_game_work.view;
    ViewSlot *dst;
    ViewSlot *src;

    if (record_selector == 0) {
        dst = &view->slot[0];
        src = &view->slot[1];
    } else {
        dst = &view->slot[2];
        src = &view->slot[3];
    }
    move_view_record(dst, src);
}
