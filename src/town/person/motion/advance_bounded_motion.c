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
void advance_bounded_motion(TownObjectRecord *entity, ObjectPosition *motion, SpriteFrameState *sprite)
{
    s32 angle;
    s32 quadrant;
    s32 speed;
    s32 max_speed;

    if (select_object_setup_path(entity, motion, sprite) != 0) {
        return;
    }

    motion->x.v += motion->velocity_x.v;
    motion->y.v += motion->velocity_y.v;
    motion->z.w.i = get_clamped_transform_coordinate(motion);

    angle = ANGLE_QUARTER_TURN - entity->heading;
    quadrant = (angle / ANGLE_QUARTER_TURN) & 3;

    switch (quadrant) {
    case 0:
        if (entity->origin_x + entity->roam_range_x < motion->x.w.i) {
            motion->x.w.i = entity->origin_x + entity->roam_range_x;
            start_random_wait_before_moving(entity, motion, sprite);
            return;
        }
        break;
    case 1:
        if (entity->origin_y + entity->roam_range_y < motion->y.w.i) {
            motion->y.w.i = entity->origin_y + entity->roam_range_y;
            start_random_wait_before_moving(entity, motion, sprite);
            return;
        }
        break;
    case 2:
        if (motion->x.w.i < entity->origin_x - entity->roam_range_x) {
            u16 center;
            u16 extent;
            center = entity->origin_x;
            extent = entity->roam_range_x;
            motion->x.w.i = center - extent;
            start_random_wait_before_moving(entity, motion, sprite);
            return;
        }
        break;
    default:
        if (motion->y.w.i < entity->origin_y - entity->roam_range_y) {
            u16 center;
            u16 extent;
            center = entity->origin_y;
            extent = entity->roam_range_y;
            motion->y.w.i = center - extent;
            start_random_wait_before_moving(entity, motion, sprite);
            return;
        }
        break;
    }

    max_speed = 0x20000;

    speed = motion->velocity_x.v + town_x_acceleration[quadrant];
    motion->velocity_x.v = speed;
    speed = abs(speed);
    speed = max_speed < speed;
    if (speed != 0) {
        motion->velocity_x.v = town_x_speed_limits[quadrant];
    }

    speed = motion->velocity_y.v + town_y_acceleration[quadrant];
    motion->velocity_y.v = speed;
    speed = abs(speed);
    speed = max_speed < speed;
    if (speed != 0) {
        motion->velocity_y.v = town_y_speed_limits[quadrant];
    }
}
