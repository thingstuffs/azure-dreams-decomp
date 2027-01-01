#include "common.h"
#include "shared/entity.h"
#include "town/scene/collision.h"

#include "town/person/object_setup.h"
#include "sdk/libgte.h"
#include "town/person/motion.h"
#include "town/person/object.h"
#include "town/person/mother/mother_event_motion.h"
#include "town/scene/motion.h"

/* Moves the actor along a curve; side contact with the player, or the timer running out, starts a random wait. */
void update_turning_motion_and_timer(TownObjectRecord *actor, ObjectPosition *position, SpriteFrameState *sprite) {
    CollisionOverlap *adjustment;
    s32 axis;
    u16 angle;

    if (select_object_setup_path(actor, position, sprite) != 0) {
        return;
    }

    angle = actor->origin_y;
    actor->origin_y -= 64;
    actor->heading = angle - 0x440;

    position->x.w.i = actor->origin_x +
                      rsin(actor->origin_y) / (0x1000 / actor->origin_x);
    position->y.w.i = actor->origin_y +
                      rcos(actor->origin_y) / (0x1000 / actor->origin_x) -
                      actor->origin_x;

    adjustment = get_box_overlap_axis(&actor->collider.head, &town_actor_control.collider);
    if (adjustment != NULL) {
        axis = adjustment->axis;
        if (axis != TOWN_OVERLAP_Z) {
            if (axis == TOWN_OVERLAP_X) {
                position->x.v -= adjustment->penetration;
            } else if (axis == TOWN_OVERLAP_Y) {
                position->y.v -= adjustment->penetration;
            }
            start_random_wait_select_setup(actor, position, sprite);
            return;
        }
    }

    actor->timer--;
    if (actor->timer <= 0) {
        start_random_wait_select_setup(actor, position, sprite);
    }
}
