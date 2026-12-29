#include "common.h"
#include "shared/position_views.h"
#include "town/player/coordinates.h"
#include "shared/game_work.h"
#include "shared/vector.h"
#include "sdk/libgte.h"
#include "town.h"
#include "town/player/motion.h"
#include "town/system.h"

/*
 * While a direction is held, trims the velocity across that direction by a small step, unless that would carry it to
 * the other side.
 */
void step_perpendicular_to_input(ObjectPosition *position_data)
{
    VECTOR direction;
    IntVector3 step;
    VECTOR velocity;
    VECTOR side_result;
    s16 input_angle;
    s32 initial_side;
    s32 fixed_coord;

    input_angle = input_angle_with_offset(g_game_work.controller.held, g_game_work.view.camera_rotation.parts.viewAngle);
    if (input_angle == -1) {
        return;
    }

    direction.vx = rsin(input_angle);
    direction.vy = rcos(input_angle);
    direction.vz = 0;

    velocity.vx = position_data->velocity_x.v / 4096;

    fixed_coord = position_data->velocity_y.v;
    if (fixed_coord < 0) {
        fixed_coord += 0xFFF;
    }
    velocity.vy = fixed_coord >> 12;
    velocity.vz = 0;

    OuterProduct0(&direction, &velocity, &side_result);
    initial_side = side_result.vz;

    if (initial_side >= 0) {
        step.x = direction.vy << 5;
        step.y = (-direction.vx) << 5;
    } else {
        step.x = (-direction.vy) << 5;
        step.y = direction.vx << 5;
    }

    velocity.vx = (position_data->velocity_x.v + step.x) / 4096;

    fixed_coord = position_data->velocity_y.v + step.y;
    if (fixed_coord < 0) {
        fixed_coord += 0xFFF;
    }
    velocity.vy = fixed_coord >> 12;
    velocity.vz = 0;

    OuterProduct0(&direction, &velocity, &side_result);
    if (initial_side >= 0) {
        if (side_result.vz < 0) {
            return;
        }
    } else if (side_result.vz >= 0) {
        return;
    }

    position_data->velocity_x.v += step.x;
    position_data->velocity_y.v += step.y;
}
