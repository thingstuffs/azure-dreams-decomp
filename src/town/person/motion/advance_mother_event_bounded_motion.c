#include "common.h"
#include "shared/entity.h"

#include "town/person/position.h"
#include "town/person/object_setup.h"
#include "sdk/libc.h"
#include "town/person/motion.h"
#include "town/person.h"
#include "town/data.h"
#include "town/person/object.h"

/* Advance motion, clamp it to the directional bound, and update velocity. */
void advance_mother_event_bounded_motion(TownObjectRecord *entity, ObjectPosition *motion_state, SpriteFrameState *sprite)
{
    s32 quadrant;
    s32 speed;
    s32 step_x;

    quadrant = ((0x400 - entity->heading) / 0x400) & 3;
    motion_state->x.v += motion_state->velocity_x.v;
    motion_state->y.v += motion_state->velocity_y.v;
    motion_state->z.w.i = query_lowered_transform_position(motion_state);

    if (select_object_setup_path(entity, motion_state, sprite) != 0) {
        return;
    }

    switch (quadrant) {
    case 0:
        if (entity->origin_x + entity->roam_range_x < motion_state->x.w.i) {
            motion_state->x.w.i = entity->origin_x + entity->roam_range_x;
            initialize_mother_event_actor(entity, motion_state, sprite);
            return;
        }
        break;
    case 1:
        if (entity->origin_y + entity->roam_range_y < motion_state->y.w.i) {
            motion_state->y.w.i = entity->origin_y + entity->roam_range_y;
            initialize_mother_event_actor(entity, motion_state, sprite);
            return;
        }
        break;
    case 2:
        if (motion_state->x.w.i < entity->origin_x - entity->roam_range_x) {
            motion_state->x.w.i = entity->origin_x - entity->roam_range_x;
            initialize_mother_event_actor(entity, motion_state, sprite);
            return;
        }
        break;
    default:
        if (motion_state->y.w.i < entity->origin_y - entity->roam_range_y) {
            motion_state->y.w.i = entity->origin_y - entity->roam_range_y;
            initialize_mother_event_actor(entity, motion_state, sprite);
            return;
        }
        break;
    }
    step_x = 0x20000;
    speed = motion_state->velocity_x.v + town_x_acceleration[quadrant];
    motion_state->velocity_x.v = speed;
    speed = abs(speed);
    speed = step_x < speed;
    if (speed != 0)
        motion_state->velocity_x.v = town_x_speed_limits[quadrant];
    speed = motion_state->velocity_y.v + town_y_acceleration[quadrant];
    motion_state->velocity_y.v = speed;
    speed = abs(speed);
    speed = step_x < speed;
    if (speed != 0)
        motion_state->velocity_y.v = town_y_speed_limits[quadrant];
}
