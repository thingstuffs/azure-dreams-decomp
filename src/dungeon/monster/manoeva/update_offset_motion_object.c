#include "common.h"
#include "shared/entity.h"
#include "shared/game_work.h"
#include "shared/object_flags.h"
#include "dungeon/monster/manoeva.h"
#include "dungeon/monster/manoeva/offset_motion_object.h"


/* Advance motion and rotation, update facing, and flag the object when its timer expires. */
void update_offset_motion_object(OffsetMotionObjectBody *object, ObjectPosition *motion_data, SpriteFrameState *sprite)
{
    u16 facing_test;
    s32 facing;
    s32 accel_x;
    s32 velocity_y;
    s32 next_velocity_y;
    s32 velocity_x;

    motion_data->x.v += motion_data->velocity_x.v;
    motion_data->y.v += motion_data->velocity_y.v;
    motion_data->z.v += motion_data->velocity_z.v;
    velocity_x = motion_data->velocity_x.v;
    accel_x = velocity_x >> 5;
    velocity_y = motion_data->velocity_y.v;
    next_velocity_y = velocity_y;
    motion_data->velocity_x.v = velocity_x + accel_x;
    next_velocity_y += next_velocity_y >> 5;
    motion_data->velocity_y.v = next_velocity_y;
    object->remaining_ticks--;
    if (object->remaining_ticks <= 0) {
        NODE_MARK_REMOVE(object);
        return;
    }
    sprite->scale_x += 0x80;
    sprite->scale_y += 0x80;
    sprite->angle_z += 0x40;

    facing = (VIEW_DIRECTION(*object->facing_source) + 2) << DIRECTION_SHIFT;
    facing_test = facing;
    sprite->angle_y = facing;
    if ((facing_test == ANGLE_QUARTER_TURN) || (facing_test == 3 * ANGLE_QUARTER_TURN)) {
        sprite->angle_y = facing + ANGLE_STEP / 2;
    }
}
