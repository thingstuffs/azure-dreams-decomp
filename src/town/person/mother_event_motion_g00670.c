/* mother event motion. */
#include "town/person/mother_event_motion_g00670.h"
#include "town/scene/collision.h"
#include "engine/window.h"
#include "town/person/motion.h"
#include "town/scene/motion.h"
#include "town/person/object.h"
#include "shared/direction.h"

/* Applies a motion offset or interpolates the position toward the object coordinates. */
void return_mother_event_to_origin(TownObjectRecord *object, ObjectPosition *position, SpriteFrameState *sprite) {
    CollisionOverlap *motion_entry;
    s32 state;
    s32 frames_left;

    motion_entry = get_box_overlap_axis(&object->collider.head, &town_actor_control.collider);
    if (motion_entry != 0) {
        state = motion_entry->axis;
        if (state != 2) {
            if (state == 0) {
                position->x.v -= motion_entry->amount;
            } else if (state == 1) {
                position->y.v -= motion_entry->amount;
            }
            begin_mother_event_pause(object, position, sprite);
            return;
        }
    }

    frames_left = --mother_event_ticks;
    if (frames_left <= 0) {
        reload_actor_animation_and_setup_path(object, position, sprite);
        clear_mother_event_record_field(object, position, sprite);
        position->x.w.i = object->origin_x;
        position->y.w.i = object->origin_y;
        return;
    }

    position->x.w.i +=
        (object->origin_x -
         position->x.w.i) / frames_left;
    position->y.w.i +=
        (object->origin_y -
         position->y.w.i) / frames_left;
}

/* Reset the object callback when the shared countdown expires after a zero check result. */
void reset_mother_event_callback_on_expiry(TownObjectRecord *object, ObjectPosition *motion, SpriteFrameState *sprite, s32 check_arg) {
    if (select_object_setup_path(object, motion, sprite) == 0) {
        if (--mother_event_ticks <= 0) {
            start_mother_event_return(object, motion, sprite);
        }
    }
}

/* Clear two state values, initialize the actor, and set its handler and randomized counter. */
void start_mother_event_idle_wait(TownObjectRecord *actor, ObjectPosition *motion, SpriteFrameState *sprite) {
    motion->velocity_x.v = motion->velocity_y.v = 0;
    set_direction_animations(actor, sprite, mother_event_idle_heading_entries);
    actor->state_callback = wait_then_choose_roaming_action;
    actor->timer = scale_random_by_limit(0x3F) + 0x15;
}

/* Try random directions against the bounds, then initialize the entity state. */
void choose_mother_event_direction(TownObjectRecord *entity, ObjectPosition *position, SpriteFrameState *sprite)
{
    s32 attempts;
    s32 direction;

    for (attempts = 0; attempts < 0x10; attempts++) {
        direction = scale_random_by_limit(4) & 0xFFFF;
        if (direction == 0) {
            s32 upper_edge;
            s32 bound_test;
            s32 extent;

            upper_edge = entity->origin_x;
            extent = entity->roam_range_x;
            bound_test = position->x.w.i;
            upper_edge += extent;
            bound_test = bound_test < upper_edge;
            if (bound_test != 0) {
                entity->heading = ANGLE_QUARTER_TURN;
                break;
            }
        } else if (direction == 1) {
            s32 upper_edge;
            s32 bound_test;
            s32 extent;

            upper_edge = entity->origin_y;
            extent = entity->roam_range_y;
            bound_test = position->y.w.i;
            upper_edge += extent;
            bound_test = bound_test < upper_edge;
            if (bound_test != 0) {
                entity->heading = 0;
                break;
            }
        } else if (direction == 2) {
            s32 lower_edge;
            s32 extent;
            s32 bound_coord;

            lower_edge = entity->origin_x;
            extent = entity->roam_range_x;
            bound_coord = position->x.w.i;
            lower_edge -= extent;
            lower_edge = lower_edge < bound_coord;
            if (lower_edge != 0) {
                entity->heading = 3 * ANGLE_QUARTER_TURN;
                break;
            }
        } else {
            s32 lower_edge;
            s32 extent;
            s32 bound_coord;

            lower_edge = entity->origin_y;
            extent = entity->roam_range_y;
            bound_coord = position->y.w.i;
            lower_edge -= extent;
            lower_edge = lower_edge < bound_coord;
            if (lower_edge != 0) {
                entity->heading = ANGLE_HALF_TURN;
                break;
            }
        }

    }

    set_direction_animations(entity, sprite, mother_event_object_entries);
    entity->state_callback = advance_bounded_roaming_motion;
}

/* Initialize the object callback and set the shared timer to 16. */
void start_mother_event_return(TownObjectRecord *object, ObjectPosition *unused_position, SpriteFrameState *sprite) {
    s32 *timer;

    set_direction_animations(object, sprite, mother_event_object_entries);
    object->state_callback = return_mother_event_to_origin;
    timer = &mother_event_ticks;
    *timer = 0x10;
}
