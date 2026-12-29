#include "common.h"
#include "shared/entity.h"

#include "town/person/position.h"
#include "town/person/object_setup.h"
#include "sdk/libc.h"
#include "town/person/motion.h"
#include "town/person.h"
#include "town/data.h"
#include "town/person/object.h"
#include "shared/direction.h"

/* Moves the actor; unless a script takes over, stops it at the edge of its roam range and restarts it, else speeds
 * it up along its heading. */
void advance_bounded_roaming_motion(TownObjectRecord *entity, ObjectPosition *motion_state, SpriteFrameState *sprite)
{
    s32 quadrant;
    s32 velocity_or_too_fast;
    s32 max_speed;

    quadrant = ((ANGLE_QUARTER_TURN - entity->heading) / ANGLE_QUARTER_TURN) & 3;
    motion_state->x.v += motion_state->velocity_x.v;
    motion_state->y.v += motion_state->velocity_y.v;
    motion_state->z.w.i = query_ground_height(motion_state);

    if (select_object_setup_path(entity, motion_state, sprite) != 0) {
        return;
    }

    switch (quadrant) {
    case 0:
        if (entity->origin_x + entity->roam_range_x < motion_state->x.w.i) {
            motion_state->x.w.i = entity->origin_x + entity->roam_range_x;
            start_mother_event_idle_wait(entity, motion_state, sprite);
            return;
        }
        break;
    case 1:
        if (entity->origin_y + entity->roam_range_y < motion_state->y.w.i) {
            motion_state->y.w.i = entity->origin_y + entity->roam_range_y;
            start_mother_event_idle_wait(entity, motion_state, sprite);
            return;
        }
        break;
    case 2:
        if (motion_state->x.w.i < entity->origin_x - entity->roam_range_x) {
            motion_state->x.w.i = entity->origin_x - entity->roam_range_x;
            start_mother_event_idle_wait(entity, motion_state, sprite);
            return;
        }
        break;
    default:
        if (motion_state->y.w.i < entity->origin_y - entity->roam_range_y) {
            motion_state->y.w.i = entity->origin_y - entity->roam_range_y;
            start_mother_event_idle_wait(entity, motion_state, sprite);
            return;
        }
        break;
    }
    max_speed = 0x20000;
    velocity_or_too_fast = motion_state->velocity_x.v + town_x_acceleration[quadrant];
    motion_state->velocity_x.v = velocity_or_too_fast;
    velocity_or_too_fast = abs(velocity_or_too_fast);
    velocity_or_too_fast = max_speed < velocity_or_too_fast;
    if (velocity_or_too_fast != 0)
        motion_state->velocity_x.v = town_x_speed_limits[quadrant];
    velocity_or_too_fast = motion_state->velocity_y.v + town_y_acceleration[quadrant];
    motion_state->velocity_y.v = velocity_or_too_fast;
    velocity_or_too_fast = abs(velocity_or_too_fast);
    velocity_or_too_fast = max_speed < velocity_or_too_fast;
    if (velocity_or_too_fast != 0)
        motion_state->velocity_y.v = town_y_speed_limits[quadrant];
}
