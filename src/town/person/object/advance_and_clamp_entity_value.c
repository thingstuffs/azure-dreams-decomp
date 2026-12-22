#include "common.h"
#include "shared/entity.h"

#include "town/person/object_setup.h"
#include "town/player.h"
#include "town/person/object.h"
#include "town/person.h"

/* Advance the object's fixed-point value and clamp it when it exceeds the limit. */
void advance_and_clamp_entity_value(TownObjectRecord *object, ObjectPosition *motion, SpriteFrameState *sprite) {
    s16 limit;

    motion->z.v = (s32) (motion->z.v + motion->velocity_z.v);
    limit = get_clamped_transform_coordinate(motion);
    if (limit < motion->z.w.i) {
        limit = get_clamped_transform_coordinate(motion);
        motion->z.w.i = limit;
        apply_object_setup_and_update(object, motion, sprite);
        return;
    }
    add_vertical_gravity(motion);
}
