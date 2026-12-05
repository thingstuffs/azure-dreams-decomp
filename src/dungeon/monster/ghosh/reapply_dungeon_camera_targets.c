#include "common.h"
#include "dungeon/player/camera_depth_presets_data.h"
#include "shared/game_work.h"
#include "engine/camera.h"
#include "engine/camera/interpolation.h"

extern CameraRotationTarget ghosh_camera_rotation_target;

/* Initializes the destination state from the source and submits it for processing. */
void reapply_dungeon_camera_targets(void)
{
    CameraRotationTarget *destinationState = &ghosh_camera_rotation_target;

    destinationState->z = 0;
    g_game_work.view.slot[2].callback = 0;
    ghosh_camera_rotation_target.x = dungeon_camera_targets.rotation.x;
    destinationState->y = dungeon_camera_targets.rotation.y;
    queue_view_slot(1);
    set_camera_targets(0, destinationState, 10);
}
