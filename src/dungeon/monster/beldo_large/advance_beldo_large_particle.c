#include "shared/object_flags.h"
#include "shared/object_node.h"
#include "common.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"
#include "dungeon/monster/beldo_large/timed_offset_motion.h"

extern struct {
    s32 value;
    s32 pad[2];
} D_800814A0;

/* Advances motion and byte state, flagging completion near the target or when the timer expires. */
void advance_beldo_large_particle(TimedOffsetMotionBody *obj, ObjectPosition *pos, SpriteFrameState *sprite)
{
    s32 distance;
    s32 pos_coord;
    s32 target_coord;
    s32 channel_value;
    s32 velocity_x;
    s32 velocity_y;
    s32 velocity_z;
    s32 accel_x;
    s32 accel_y;
    s32 accel_z;
    u16 remaining_time;

    pos->x.v += obj->velocity_x;
    pos->y.v += obj->velocity_y;
    pos->z.v += obj->velocity_z;

    velocity_x = obj->velocity_x;
    accel_x = obj->acceleration_x;
    accel_y = obj->acceleration_y;
    accel_z = obj->acceleration_z;
    /* BYTES: sched1/sched2 region barrier or tie: unwrap reorders independent insns (no memory dependence) (ledger/onetrip_loadbearing.jsonl: dungeon/func_81339BB0). */
    do {
        *& obj->velocity_x = velocity_x + accel_x;
    } while (0);
    velocity_y = obj->velocity_y;
    velocity_z = obj->velocity_z;
    *&obj->velocity_y = velocity_y + accel_y;
    *&obj->velocity_z = velocity_z + accel_z;

    distance = obj->target_x - (pos_coord = pos->x.w.i);
    if (distance < 0) {
        distance = -distance;
    }
    if (distance < 0x10) {
        target_coord = obj->target_y;
        pos_coord = pos->y.w.i;
        distance = target_coord - pos_coord;
        if (distance < 0) {
            distance = -distance;
        }
        if (distance < 0x10) {
            target_coord = obj->target_z;
            pos_coord = pos->z.w.i;
            distance = target_coord - pos_coord;
            if (distance < 0) {
                distance = -distance;
            }
            if (distance < 0x10) {
                NODE_HEADER(obj)->flags |= 0x8000;
                D_800814A0.value = D_800814A0.value | OBJECT_REMOVE_PENDING;
            }
        }
    }

    if (sprite->color.c.r < 0x80) {
        channel_value = sprite->color.c.b + 8;
        sprite->color.c.b = channel_value;
        sprite->color.c.g = channel_value;
        sprite->color.c.r = channel_value;
    }

    remaining_time = obj->timer - 8;
    obj->timer = remaining_time;
    if ((remaining_time << 0x10) <= 0) {
        NODE_HEADER(obj)->flags |= 0x8000;
        D_800814A0.value = D_800814A0.value | OBJECT_REMOVE_PENDING;
    }
}
