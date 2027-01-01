#include "common.h"
#include "shared/entity.h"
#include "town/scene/collision.h"

#include "town/person/object_setup.h"
#include "sdk/libgte.h"
#include "town/person/object.h"
#include "town/person/mother/mother_event_motion.h"
#include "town/scene/motion.h"

/* Moves the actor along a curve; side contact with the player, or the timer running out, starts a random wait. */
void update_object_orbit_and_timer(TownObjectRecord *object, ObjectPosition *position, SpriteFrameState *sprite) {
    CollisionOverlap *overlap;
    u16 angle;

    if (select_object_setup_path(object, position, sprite) != 0) {
        return;
    }

    angle = object->origin_y;
    object->origin_y += 64;
    object->heading = angle + 0x440;

    position->x.w.i = object->origin_x +
                      rsin(object->origin_y) / (0x1000 / object->origin_x);
    position->y.w.i = object->origin_y +
                      rcos(object->origin_y) / (0x1000 / object->origin_x) -
                      object->origin_x;

    overlap = get_box_overlap_axis(&object->collider.head, &town_actor_control.collider);
    if (overlap != NULL && overlap->axis != TOWN_OVERLAP_Z) {
        if (overlap->axis == TOWN_OVERLAP_X) {
            position->x.v -= overlap->penetration;
        } else {
            position->y.v -= overlap->penetration;
        }
    } else {
        object->timer--;
        if (object->timer > 0) {
            return;
        }
    }
    start_random_wait_select_setup(object, position, sprite);
}
