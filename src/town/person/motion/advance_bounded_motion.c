#include "common.h"

#include "town/person/object_setup.h"
#include "sdk/libc.h"
#include "town/person/motion.h"
#include "town/person/state.h"
#include "town/data.h"
#include "town/person/object.h"
#include "shared/direction.h"
#include "town/person.h"

/* Skip movement during script or map-change handling. Otherwise move, clamp and wait if past the heading's
 * boundary, or apply the quadrant's acceleration and speed limits. */
void update_bounded_motion(TownObjectRecord *entity, ObjectPosition *position, SpriteFrameState *sprite) {
    s32 angle;
    s32 quadrant;
    s32 speed;
    s32 max_speed;

    if (select_object_setup_path(entity, position, sprite) != 0) {
        return;
    }

    position->x.v += position->velocity_x.v;
    position->y.v += position->velocity_y.v;
    position->z.w.i = get_clamped_transform_coordinate(position);

    angle = ANGLE_QUARTER_TURN - entity->heading;
    quadrant = (angle / ANGLE_QUARTER_TURN) & 3;

    switch (quadrant) {
    case ROAM_POSITIVE_X:
        if (entity->origin_x + entity->roam_range_x < position->x.w.i) {
            position->x.w.i = entity->origin_x + entity->roam_range_x;
            start_random_wait_before_moving(entity, position, sprite);
            return;
        }
        break;
    case ROAM_POSITIVE_Y:
        if (entity->origin_y + entity->roam_range_y < position->y.w.i) {
            position->y.w.i = entity->origin_y + entity->roam_range_y;
            start_random_wait_before_moving(entity, position, sprite);
            return;
        }
        break;
    case ROAM_NEGATIVE_X:
        if (position->x.w.i < entity->origin_x - entity->roam_range_x) {
            u16 center;
            u16 extent;
            center = entity->origin_x;
            extent = entity->roam_range_x;
            position->x.w.i = center - extent;
            start_random_wait_before_moving(entity, position, sprite);
            return;
        }
        break;
    default:
        if (position->y.w.i < entity->origin_y - entity->roam_range_y) {
            u16 center;
            u16 extent;
            center = entity->origin_y;
            extent = entity->roam_range_y;
            position->y.w.i = center - extent;
            start_random_wait_before_moving(entity, position, sprite);
            return;
        }
        break;
    }

    max_speed = 0x20000;

    speed = position->velocity_x.v + town_x_acceleration[quadrant];
    position->velocity_x.v = speed;
    speed = abs(speed);
    speed = max_speed < speed;
    if (speed != 0) {
        position->velocity_x.v = town_x_speed_limits[quadrant];
    }

    speed = position->velocity_y.v + town_y_acceleration[quadrant];
    position->velocity_y.v = speed;
    speed = abs(speed);
    speed = max_speed < speed;
    if (speed != 0) {
        position->velocity_y.v = town_y_speed_limits[quadrant];
    }
}
