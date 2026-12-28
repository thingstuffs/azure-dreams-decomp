#include "common.h"
#include "shared/entity.h"
#include "town/person/position.h"

#include "town/person/object_setup.h"
#include "town/player.h"
#include "town/person/object.h"

/* Advance the object's position and stop its movement when it exceeds the limit. */
void fall_person_after_apex(TownObjectRecord *object, ObjectPosition *motion, SpriteFrameState *sprite) {
    motion->z.v += motion->velocity_z.v;
    if (query_ground_height(motion) < motion->z.w.i) {
        motion->z.w.i = query_ground_height(motion);
        motion->velocity_z.v = 0;
        reset_person_animation_and_script_handler(object, motion, sprite);
        return;
    }
    add_vertical_gravity(motion);
}
