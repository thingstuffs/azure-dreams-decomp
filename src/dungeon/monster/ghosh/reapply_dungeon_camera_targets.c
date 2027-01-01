#include "common.h"
#include "dungeon/player/camera_depth_presets_data.h"
#include "shared/game_work.h"
#include "engine/camera.h"
#include "engine/camera/interpolation.h"
#include "dungeon/monster/ghosh/entries.h"

/* Starts a camera move of 10 steps to the X and Y rotation of the dungeon camera, with Z rotation zero. */
void reapply_dungeon_camera_targets(void) {
    Vec3s *target_rotation = &ghosh_camera_rotation_target;

    target_rotation->z = 0;
    g_game_work.view.slot[VIEW_SLOT_ROTATION].callback = NULL;
    ghosh_camera_rotation_target.x = dungeon_camera_targets.rotation.x;
    target_rotation->y = dungeon_camera_targets.rotation.y;
    queue_view_slot(CAMERA_PAIR_ROTATION);
    set_camera_targets(NULL, target_rotation, 10);
}
