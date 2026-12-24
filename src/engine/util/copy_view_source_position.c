#include "shared/vec3s.h"
#include "shared/game_work.h"
#include "engine/util.h"

/* Copies the position that the view slot's data word points to into the camera position. The sibling
 * copy_camera_position_from_object reads an ObjectPosition. */
void copy_view_source_position(struct Vec3s **source)
{
    struct Vec3s *position = *source;

    g_game_work.view.camera_position.vx = position->x;
    g_game_work.view.camera_position.vy = position->y;
    g_game_work.view.camera_position.vz = position->z;
}
