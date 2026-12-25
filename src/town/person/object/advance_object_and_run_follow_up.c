#include "common.h"
#include "shared/town_object.h"
#include "shared/entity.h"
#include "town/person/object.h"
#include "town/player.h"
#include "shared/direction.h"

/* Advance the object and motion state, then run the follow-up handler for a nonnegative step. */
void advance_object_and_run_follow_up(TownObjectRecord *object, ObjectPosition *motion, SpriteFrameState *sprite) {
    object->heading += ANGLE_QUARTER_TURN;
    motion->z.v += motion->velocity_z.v;
    add_vertical_gravity(motion);
    if (motion->velocity_z.v >= 0) {
        func_800CE04C(object, motion, sprite);
    }
}
