#include "common.h"
#include "shared/entity.h"
#include "town/person/position.h"

#include "town/person/object_setup.h"
#include "town/player.h"
#include "town/person/object.h"

/* Advance the object's position and stop its movement when it exceeds the limit. */
void advance_object_position(TownObjectRecord *object, ObjectPosition *motion, SpriteFrameState *sprite) {
    motion->z.v = (s32) (motion->z.v + motion->velocity_z.v);
    if (query_lowered_transform_position(motion) < motion->z.w.i) {
        motion->z.w.i = query_lowered_transform_position(motion);
        motion->velocity_z.v = 0;
        apply_object_setup_and_update(object, motion, sprite);
        return;
    }
    add_vertical_gravity(motion);
}
