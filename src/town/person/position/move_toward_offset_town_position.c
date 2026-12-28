#include "town/person/position_callbacks_api.h"
#include "town/person/offset_target_data.h"
#include "common.h"

#include "town/person/object_setup.h"
#include "town/person/object.h"

/* Moves the person to 96 units beyond the town target on Y until the countdown ends, then goes on with the normal
 * update. */
void move_toward_offset_town_position(TownObjectRecord *actor, ObjectPosition *position, SpriteFrameState *sprite)
{
    TownOffsetTargetCoords *coords;
    s32 coord_x;
    s32 base_y;
    s32 coord_y;
    s32 ticks_left;
    u32 target_x;
    u32 target_y;
    s16 countdown;

    coords = person_offset_target_owner->coords;
    coord_x = coords->x;
    base_y = coords->y;
    countdown = --actor->timer;
    ticks_left = countdown;
    coord_y = base_y + 0x60;
    target_x = coord_x << 16;
    coord_x = target_x;
    target_y = coord_y << 16;
    coord_y = target_y;

    if (ticks_left <= 0) {
        position->x.v = target_x;
        position->y.v = target_y;
        reset_person_animation_and_script_handler(actor, position, sprite);
        return;
    }

    position->x.v +=
        (coord_x - position->x.v) / ticks_left;
    position->y.v +=
        (coord_y - position->y.v) / actor->timer;
}
