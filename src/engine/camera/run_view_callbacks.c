#include "common.h"
#include "shared/game_work.h"
#include "engine/camera.h"
#include "engine/resource.h"

/* Processes two dispatch-slot pairs, then rebuilds matrices. */
void run_view_callbacks(void) {
    GameWork *game_work = &g_game_work;
    run_view_slot_callback(&game_work->view.slot[VIEW_SLOT_POSITION], &game_work->view.slot[VIEW_SLOT_POSITION_QUEUED],
                           CAMERA_PAIR_POSITION);
    run_view_slot_callback(&game_work->view.slot[VIEW_SLOT_ROTATION], &game_work->view.slot[VIEW_SLOT_ROTATION_QUEUED],
                           CAMERA_PAIR_ROTATION);
    compose_and_install_camera_transform();
}
