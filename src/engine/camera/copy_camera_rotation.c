#include "common.h"
#include "shared/entity_objects.h"
#include "shared/game_work.h"
#include "engine/camera.h"
#include "engine/resource.h"
#include "slus/data.h"

/*
 * Copies the reference entity's integer X/Y/Z into the camera position and installs the composed camera
 * transform.
 * game_view_state_alias is g_game_work.view declared on its own, because reaching it through g_game_work does
 * not match.
 */
void copy_camera_rotation(void)
{
    game_view_state_alias.camera_position.camera_position_x = view_reference_entity.x.w.i;
    game_view_state_alias.camera_position.camera_position_y = view_reference_entity.y.w.i;
    game_view_state_alias.camera_position.camera_position_z = view_reference_entity.z.w.i;
    compose_and_install_camera_transform();
}
