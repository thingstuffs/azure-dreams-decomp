#include "shared/object_flags.h"
#include "common.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"

typedef struct ObjectState {
    u8 pad00[0x18];
    u16 timer;
    s16 pad1A;
    s16 x;
    s16 y;
    s16 z;
    u8 pad22[0x3A];
    s32 dx;
    s32 dy;
    s32 dz;
    s32 ddx;
    s32 ddy;
    s32 ddz;
} ObjectState;

extern struct {
    s32 value;
    s32 pad[2];
} D_800814A0;

/* Advances motion and byte state, flagging completion near the target or when the timer expires. */
void advance_beldo_large_particle(ObjectState *obj, ObjectPosition *pos, SpriteFrameState *sprite)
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

    pos->x.v += obj->dx;
    pos->y.v += obj->dy;
    pos->z.v += obj->dz;

    velocity_x = obj->dx;
    accel_x = obj->ddx;
    accel_y = obj->ddy;
    accel_z = obj->ddz;
    /* BYTES: sched1/sched2 region barrier or tie: unwrap reorders independent insns (no memory dependence) (ledger/onetrip_loadbearing.jsonl: dungeon/func_81339BB0). */
    do {
        *& obj->dx = velocity_x + accel_x;
    } while (0);
    velocity_y = obj->dy;
    velocity_z = obj->dz;
    *&obj->dy = velocity_y + accel_y;
    *&obj->dz = velocity_z + accel_z;

    distance = obj->x - (pos_coord = pos->x.w.i);
    if (distance < 0) {
        distance = -distance;
    }
    if (distance < 0x10) {
        target_coord = obj->y;
        pos_coord = pos->y.w.i;
        distance = target_coord - pos_coord;
        if (distance < 0) {
            distance = -distance;
        }
        if (distance < 0x10) {
            target_coord = obj->z;
            pos_coord = pos->z.w.i;
            distance = target_coord - pos_coord;
            if (distance < 0) {
                distance = -distance;
            }
            if (distance < 0x10) {
                *((u16 *)obj - 1) |= 0x8000;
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
        *((u16 *)obj - 1) |= 0x8000;
        D_800814A0.value = D_800814A0.value | OBJECT_REMOVE_PENDING;
    }
}
