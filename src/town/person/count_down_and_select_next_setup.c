#include "common.h"
#include "town/scene/collision.h"
#include "shared/town_object.h"

#include "town/person/object_setup.h"
#include "town/person/object.h"
#include "engine/window.h"
#include "town/person.h"
#include "town/person/mother/mother_event_motion.h"
#include "town/scene/motion.h"

/* Pause the countdown for a pending script, a map change or side contact with the player. At expiry, randomly
 * choose init_orbiting_object or init_turning_object. */
void count_down_and_select_next_setup(TownObjectRecord *object, ObjectPosition *position, SpriteFrameState *sprite) {
    CollisionOverlap *overlap;
    s16 ticks_left;

    if ((select_object_setup_path(object, position, sprite) == 0) &&
        ((overlap = get_box_overlap_axis(&object->collider.head, &town_actor_control.collider), (overlap == NULL)) ||
         (overlap->axis == TOWN_OVERLAP_Z)) &&
        (ticks_left = object->timer - 1, object->timer = ticks_left, ticks_left <= 0)) {
        if (scale_random_by_limit(2) & 0xFFFF) {
            init_orbiting_object(object, position, sprite);
            return;
        }
        init_turning_object(object, position, sprite);
    }
}
