#include "town/person/motion_callbacks_api.h"
#include "town/person/offset_target_data.h"
#include "common.h"

#include "town/person/object_setup.h"
#include "town/person/object.h"
#include "town/person/motion.h"

/* Move toward the offset target position and finish when the timer expires. */
void move_toward_offset_target(TownObjectRecord *object, ObjectPosition *position, SpriteFrameState *sprite)
{
    TownOffsetTargetCoords *target;
    s32 raw_x;
    s32 raw_y;
    s32 coord_x;
    s32 coord_y;
    s32 frames_left;
    u32 target_x;
    u32 target_y;
    s16 timer;

    target = person_offset_target_owner->coords;
    raw_x = target->x;
    raw_y = target->y;
    timer = --object->timer;
    frames_left = timer;
    coord_x = raw_x + 0x60;
    coord_y = raw_y + 0x20;
    target_x = coord_x << 16;
    coord_x = target_x;
    target_y = coord_y << 16;
    coord_y = target_y;

    if (frames_left <= 0) {
        position->x.v = target_x;
        position->y.v = target_y;
        reset_person_animation_and_script_handler(object, position, sprite);
        return;
    }

    position->x.v += (coord_x - position->x.v) / frames_left;
    position->y.v +=
        (coord_y - position->y.v) / object->timer;
}
