#include "common.h"
#include "shared/entity.h"
#include "town/scene/collision.h"

#include "town/person/object_setup.h"
#include "sdk/libgte.h"
#include "town/person/object.h"
#include "town/person/mother_event_motion_g00670.h"
#include "town/scene/motion.h"


/* Update the object's orbit, apply a movement offset, and advance its timed state. */
void update_object_orbit_and_timer(TownObjectRecord *object, ObjectPosition *position, SpriteFrameState *update_arg, s32 check_param) {
    CollisionOverlap *motion_entry;
    s32 axis;
    u16 angle;
    u16 timer;

    if (select_object_setup_path(object, position, update_arg) != 0) {
        return;
    }

    angle = (u16)object->origin_y;
    object->origin_y = angle + 0x40;
    object->heading = angle + 0x440;

    position->x.w.i = ((u16)object->origin_x) +
        rsin((object->origin_y)) / (0x1000 / object->origin_x);
    position->y.w.i = (u16)object->origin_y +
        rcos((object->origin_y)) / (0x1000 / object->origin_x) -
        ((u16)object->origin_x);

    motion_entry = get_box_overlap_axis(object, &town_actor_control.collider);
    if (motion_entry != 0 && (axis = motion_entry->axis) != 2) {
        if (axis == 0) {
            position->x.v -= motion_entry->amount;
        } else {
            position->y.v -= motion_entry->amount;
        }
    } else {
        timer = object->timer - 1;
        object->timer = timer;
        if ((s32)(timer << 16) > 0) {
            return;
        }
    }
    start_random_wait_select_setup(object, position, update_arg);
}
