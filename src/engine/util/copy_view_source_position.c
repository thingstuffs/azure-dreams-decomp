#include "shared/vec3s.h"
#include "shared/game_work.h"
#include "engine/util.h"

/* View slot callback: copies the position that the work's vector points to into the camera position. The sibling
 * copy_camera_position_from_object reads an ObjectPosition. */
void copy_view_source_position(ViewSlotWork *work) {
    struct Vec3s *position = work->vector;

    g_game_work.view.camera_position.vx = position->x;
    g_game_work.view.camera_position.vy = position->y;
    g_game_work.view.camera_position.vz = position->z;
}
