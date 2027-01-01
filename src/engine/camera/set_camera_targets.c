#include "engine/camera/interpolation.h"
#include "common.h"
#include "sdk/abs.h"
#include "shared/game_work.h"

#include "engine/camera.h"

/* Set position and rotation targets, adjusting rotation components across the 12-bit wrap. */
void set_camera_targets(s16 *target_position, Vec3s *target_rotation, u16 duration) {
    GameView *view = &g_game_work.view;
    u16 current_angle;

    if (target_position != NULL) {
        init_three_component_interpolation(&view->slot[VIEW_SLOT_POSITION].work.interpolation, target_position,
                                           duration, &view->camera_position.vx);
    }
    if (target_rotation != NULL) {
        /* Both angles are taken to -0x800..0x7FF; if they lie more than half a turn apart, the target goes to the turn of the present angle. */
        target_rotation->x = target_rotation->x & ANGLE_HALF_TURN ? target_rotation->x | FACING_SIGN_BITS
                                                                  : target_rotation->x & ANGLE_HALF_TURN_MASK;
        current_angle = view->camera_rotation.parts.camera_rotation_x & ANGLE_HALF_TURN
                            ? view->camera_rotation.parts.camera_rotation_x | FACING_SIGN_BITS
                            : view->camera_rotation.parts.camera_rotation_x & ANGLE_HALF_TURN_MASK;
        view->camera_rotation.parts.camera_rotation_x = current_angle;
        if (abs(target_rotation->x - view->camera_rotation.parts.camera_rotation_x) > ANGLE_HALF_TURN) {
            target_rotation->x = (current_angle & 0xF000) | (target_rotation->x & ANGLE_MASK);
        }
        target_rotation->y = target_rotation->y & ANGLE_HALF_TURN ? target_rotation->y | FACING_SIGN_BITS
                                                                  : target_rotation->y & ANGLE_HALF_TURN_MASK;
        current_angle = view->camera_rotation.parts.camera_rotation_y & ANGLE_HALF_TURN
                            ? view->camera_rotation.parts.camera_rotation_y | FACING_SIGN_BITS
                            : view->camera_rotation.parts.camera_rotation_y & ANGLE_HALF_TURN_MASK;
        view->camera_rotation.parts.camera_rotation_y = current_angle;
        if (abs(target_rotation->y - view->camera_rotation.parts.camera_rotation_y) > ANGLE_HALF_TURN) {
            target_rotation->y = (current_angle & 0xF000) | (target_rotation->y & ANGLE_MASK);
        }
        target_rotation->z = target_rotation->z & ANGLE_HALF_TURN ? target_rotation->z | FACING_SIGN_BITS
                                                                  : target_rotation->z & ANGLE_HALF_TURN_MASK;
        current_angle = view->camera_rotation.parts.viewAngle & ANGLE_HALF_TURN
                            ? view->camera_rotation.parts.viewAngle | FACING_SIGN_BITS
                            : view->camera_rotation.parts.viewAngle & ANGLE_HALF_TURN_MASK;
        view->camera_rotation.parts.viewAngle = current_angle;
        if (abs(target_rotation->z - view->camera_rotation.parts.viewAngle) > ANGLE_HALF_TURN) {
            target_rotation->z = (current_angle & 0xF000) | (target_rotation->z & ANGLE_MASK);
        }
        init_three_component_interpolation(&view->slot[VIEW_SLOT_ROTATION].work.interpolation, &target_rotation->x,
                                           duration, &view->camera_rotation.parts.camera_rotation_x);
    }
}
