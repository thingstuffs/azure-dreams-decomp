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

/* Move first and return if a script or map change is pending. Past the boundary, stop and wait. Otherwise
 * apply the acceleration and speed limits for this heading. */
void update_bounded_roaming_motion(TownObjectRecord *entity, ObjectPosition *position, SpriteFrameState *sprite) {
    s32 quadrant;
    s32 velocity_or_too_fast;
    s32 max_speed;

    quadrant = ((ANGLE_QUARTER_TURN - entity->heading) / ANGLE_QUARTER_TURN) & 3;
    position->x.v += position->velocity_x.v;
    position->y.v += position->velocity_y.v;
    position->z.w.i = query_ground_height(position);

    if (select_object_setup_path(entity, position, sprite) != 0) {
        return;
    }

    switch (quadrant) {
    case ROAM_POSITIVE_X:
        if (entity->origin_x + entity->roam_range_x < position->x.w.i) {
            position->x.w.i = entity->origin_x + entity->roam_range_x;
            start_mother_event_idle_wait(entity, position, sprite);
            return;
        }
        break;
    case ROAM_POSITIVE_Y:
        if (entity->origin_y + entity->roam_range_y < position->y.w.i) {
            position->y.w.i = entity->origin_y + entity->roam_range_y;
            start_mother_event_idle_wait(entity, position, sprite);
            return;
        }
        break;
    case ROAM_NEGATIVE_X:
        if (position->x.w.i < entity->origin_x - entity->roam_range_x) {
            position->x.w.i = entity->origin_x - entity->roam_range_x;
            start_mother_event_idle_wait(entity, position, sprite);
            return;
        }
        break;
    default:
        if (position->y.w.i < entity->origin_y - entity->roam_range_y) {
            position->y.w.i = entity->origin_y - entity->roam_range_y;
            start_mother_event_idle_wait(entity, position, sprite);
            return;
        }
        break;
    }
    max_speed = 0x20000;
    velocity_or_too_fast = position->velocity_x.v + town_x_acceleration[quadrant];
    position->velocity_x.v = velocity_or_too_fast;
    velocity_or_too_fast = abs(velocity_or_too_fast);
    velocity_or_too_fast = max_speed < velocity_or_too_fast;
    if (velocity_or_too_fast != 0)
        position->velocity_x.v = town_x_speed_limits[quadrant];
    velocity_or_too_fast = position->velocity_y.v + town_y_acceleration[quadrant];
    position->velocity_y.v = velocity_or_too_fast;
    velocity_or_too_fast = abs(velocity_or_too_fast);
    velocity_or_too_fast = max_speed < velocity_or_too_fast;
    if (velocity_or_too_fast != 0)
        position->velocity_y.v = town_y_speed_limits[quadrant];
}
