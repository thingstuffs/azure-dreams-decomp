#include "common.h"
#include "town/scene/collision.h"
#include "shared/town_object.h"

#include "town/person/object_setup.h"
#include "town/person/object.h"
#include "engine/window.h"
#include "town/person.h"
#include "town/person/mother_event_motion_g00670.h"
#include "town/scene/motion.h"

/* Count down when the object is ready and choose its next setup when the timer expires. */
void count_down_and_select_next_setup(TownObjectRecord *object, ObjectPosition *position, SpriteFrameState *sprite, s32 check_param) {
    CollisionOverlap *state;
    u16 ticks_left;

    if ((select_object_setup_path(object, position, sprite) == 0) &&
        ((state = get_box_overlap_axis(&object->collider.head, &town_actor_control.collider), (state == 0)) || (state->axis == 2)) &&
        (ticks_left = object->timer - 1,
         object->timer = ticks_left, (s16)ticks_left <= 0)) {
        if (scale_random_by_limit(2) & 0xFFFF) {
            initialize_orbiting_object(object, position, sprite);
            return;
        }
        func_800CDE4C(object, position, sprite);
    }
}
