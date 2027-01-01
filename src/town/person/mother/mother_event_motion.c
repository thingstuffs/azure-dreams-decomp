/* Mother's event movement: roaming inside her area, pausing, and returning to her starting point. */
#include "town/person/mother/mother_event_motion.h"
#include "town/scene/collision.h"
#include "engine/window.h"
#include "town/person/motion.h"
#include "town/scene/motion.h"
#include "town/person/object.h"
#include "shared/direction.h"

/* On side contact with the player, pushes the actor out and pauses; else moves it back to its origin over the
 * countdown. */
void return_mother_event_to_origin(TownObjectRecord *object, ObjectPosition *position, SpriteFrameState *sprite) {
    CollisionOverlap *overlap;
    s32 axis;
    s32 frames_left;

    overlap = get_box_overlap_axis(&object->collider.head, &town_actor_control.collider);
    if (overlap != NULL) {
        axis = overlap->axis;
        if (axis != TOWN_OVERLAP_Z) {
            if (axis == TOWN_OVERLAP_X) {
                position->x.v -= overlap->penetration;
            } else if (axis == TOWN_OVERLAP_Y) {
                position->y.v -= overlap->penetration;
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

    position->x.w.i += (object->origin_x - position->x.w.i) / frames_left;
    position->y.w.i += (object->origin_y - position->y.w.i) / frames_left;
}

/* Reset the object callback when the shared countdown expires after a zero check result. */
void reset_mother_event_callback_on_expiry(TownObjectRecord *object, ObjectPosition *motion, SpriteFrameState *sprite,
                                           s32 unused_arg) {
    if (select_object_setup_path(object, motion, sprite) == 0) {
        if (--mother_event_ticks <= 0) {
            start_mother_event_return(object, motion, sprite);
        }
    }
}

/* Stop Mother's horizontal motion, switch to idle frames and wait a random time before choosing a roaming action. */
void start_mother_event_idle_wait(TownObjectRecord *actor, ObjectPosition *position, SpriteFrameState *sprite) {
    position->velocity_x.v = position->velocity_y.v = 0;
    set_direction_animations(actor, sprite, mother_event_idle_heading_entries);
    actor->state_callback = wait_then_choose_roaming_action;
    actor->timer = scale_random_by_limit(63) + 21;
}

/* Try random directions against the bounds, then initialize the entity state. */
void choose_mother_event_direction(TownObjectRecord *entity, ObjectPosition *position, SpriteFrameState *sprite) {
    s32 attempts;
    s32 direction;

    for (attempts = 0; attempts < 0x10; attempts++) {
        direction = scale_random_by_limit(ROAM_DIRECTION_COUNT) & 0xFFFF;
        if (direction == ROAM_POSITIVE_X) {
            s32 upper_edge;
            s32 coord_or_below_edge;
            s32 extent;

            upper_edge = entity->origin_x;
            extent = entity->roam_range_x;
            coord_or_below_edge = position->x.w.i;
            upper_edge += extent;
            coord_or_below_edge = coord_or_below_edge < upper_edge;
            if (coord_or_below_edge != 0) {
                entity->heading = ANGLE_QUARTER_TURN;
                break;
            }
        } else if (direction == ROAM_POSITIVE_Y) {
            s32 upper_edge;
            s32 coord_or_below_edge;
            s32 extent;

            upper_edge = entity->origin_y;
            extent = entity->roam_range_y;
            coord_or_below_edge = position->y.w.i;
            upper_edge += extent;
            coord_or_below_edge = coord_or_below_edge < upper_edge;
            if (coord_or_below_edge != 0) {
                entity->heading = 0;
                break;
            }
        } else if (direction == ROAM_NEGATIVE_X) {
            s32 origin_edge_or_inside;
            s32 extent;
            s32 current_coord;

            origin_edge_or_inside = entity->origin_x;
            extent = entity->roam_range_x;
            current_coord = position->x.w.i;
            origin_edge_or_inside -= extent;
            origin_edge_or_inside = origin_edge_or_inside < current_coord;
            if (origin_edge_or_inside != 0) {
                entity->heading = 3 * ANGLE_QUARTER_TURN;
                break;
            }
        } else {
            s32 origin_edge_or_inside;
            s32 extent;
            s32 current_coord;

            origin_edge_or_inside = entity->origin_y;
            extent = entity->roam_range_y;
            current_coord = position->y.w.i;
            origin_edge_or_inside -= extent;
            origin_edge_or_inside = origin_edge_or_inside < current_coord;
            if (origin_edge_or_inside != 0) {
                entity->heading = ANGLE_HALF_TURN;
                break;
            }
        }
    }

    set_direction_animations(entity, sprite, mother_event_object_entries);
    entity->state_callback = update_bounded_roaming_motion;
}

/* Start the mother event's return to its original X and Y with directional animations and a shared timer of 16. */
void start_mother_event_return(TownObjectRecord *object, ObjectPosition *unused_position, SpriteFrameState *sprite) {
    s32 *timer;

    set_direction_animations(object, sprite, mother_event_object_entries);
    object->state_callback = return_mother_event_to_origin;
    timer = &mother_event_ticks;
    *timer = 16;
}
