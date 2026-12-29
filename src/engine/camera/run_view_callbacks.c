#include "common.h"
#include "shared/game_work.h"
#include "engine/camera.h"
#include "engine/resource.h"

/* Processes two dispatch-slot pairs, then rebuilds matrices. */
void run_view_callbacks(void)
{
    GameWork *game_work = &g_game_work;
    run_view_slot_callback(&game_work->view.slot[0], &game_work->view.slot[1], 0);
    run_view_slot_callback(&game_work->view.slot[2], &game_work->view.slot[3], 1);
    compose_and_install_camera_transform();
}
