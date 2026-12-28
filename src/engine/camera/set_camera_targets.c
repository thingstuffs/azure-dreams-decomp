#include "engine/camera/interpolation.h"
#include "common.h"
#include "sdk/abs.h"
#include "shared/game_work.h"

#include "engine/camera.h"

/* Set position and rotation targets, adjusting rotation components across the 12-bit wrap. */
void set_camera_targets(s16 *target_position, Vec3s *target_rotation, u16 transition_param)
{
    GameView *state = &g_game_work.view;
    u16 heading;

    if (target_position != 0) {
        initialize_three_component_interpolation(&state->slot[0].work.interpolation, target_position, transition_param, &state->camera_position.vx);
    }
    if (target_rotation != 0) {
        /* Both angles are taken to -0x800..0x7FF; if they lie more than half a turn apart, the target goes to the turn of the present angle. */
        target_rotation->x = target_rotation->x & ANGLE_HALF_TURN ? target_rotation->x | 0xF800 : target_rotation->x & 0x7FF;
        heading = state->camera_rotation.parts.camera_rotation_x & ANGLE_HALF_TURN
            ? state->camera_rotation.parts.camera_rotation_x | 0xF800
            : state->camera_rotation.parts.camera_rotation_x & 0x7FF;
        state->camera_rotation.parts.camera_rotation_x = heading;
        if (abs(target_rotation->x - state->camera_rotation.parts.camera_rotation_x) > ANGLE_HALF_TURN) {
            target_rotation->x = (heading & 0xF000) | (target_rotation->x & ANGLE_MASK);
        }
        target_rotation->y = target_rotation->y & ANGLE_HALF_TURN ? target_rotation->y | 0xF800 : target_rotation->y & 0x7FF;
        heading = state->camera_rotation.parts.camera_rotation_y & ANGLE_HALF_TURN
            ? state->camera_rotation.parts.camera_rotation_y | 0xF800
            : state->camera_rotation.parts.camera_rotation_y & 0x7FF;
        state->camera_rotation.parts.camera_rotation_y = heading;
        if (abs(target_rotation->y - state->camera_rotation.parts.camera_rotation_y) > ANGLE_HALF_TURN) {
            target_rotation->y = (heading & 0xF000) | (target_rotation->y & ANGLE_MASK);
        }
        target_rotation->z = target_rotation->z & ANGLE_HALF_TURN ? target_rotation->z | 0xF800 : target_rotation->z & 0x7FF;
        heading = state->camera_rotation.parts.viewAngle & ANGLE_HALF_TURN
            ? state->camera_rotation.parts.viewAngle | 0xF800
            : state->camera_rotation.parts.viewAngle & 0x7FF;
        state->camera_rotation.parts.viewAngle = heading;
        if (abs(target_rotation->z - state->camera_rotation.parts.viewAngle) > ANGLE_HALF_TURN) {
            target_rotation->z = (heading & 0xF000) | (target_rotation->z & ANGLE_MASK);
        }
        initialize_three_component_interpolation(&state->slot[2].work.interpolation, &target_rotation->x, transition_param, &state->camera_rotation.parts.camera_rotation_x);
    }
}
