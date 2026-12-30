#ifndef TOWN_PERSON_MOTION_TIMED_FLAG_OBJECT_STEPS_H
#define TOWN_PERSON_MOTION_TIMED_FLAG_OBJECT_STEPS_H
/* Move by the saved X and Y steps while the decremented timer is positive, then advance the phase. */

#include "common.h"

#include "shared/town_object.h"

/* Integer-half position/step view of the town object moved by the phase helper.
 * move_flag_object_until_timer_expiry installs per-tick steps and advances these coordinates. */
typedef struct {
    u8 pad0[2];
    u16 x; /* integer X coordinate, increased by step_x each active movement tick */
    u8 pad4[2];
    u16 y; /* integer Y coordinate, increased by step_y each active movement tick */
    u8 pad8[6];
    u16 step_x; /* X step per movement tick, copied from the step_x argument */
    u8 pad10[2];
    u16 step_y; /* Y step per movement tick, copied from the step_y argument */
} TownCf814Obj;

void move_flag_object_until_timer_expiry(TownObjectRecord *object, TownCf814Obj *target,
                                         struct SpriteFrameState *unused_sprite, s32 duration, s32 step_x, s32 step_y);
void move_flag_object_toward_negative_y(TownObjectRecord *object, TownCf814Obj *position,
                                        struct SpriteFrameState *sprite);
void move_flag_object_by_step_16_minus_4_plus_8(TownObjectRecord *object, TownCf814Obj *position,
                                                struct SpriteFrameState *sprite);
void move_flag_object_by_step_16_plus_8_minus_4(TownObjectRecord *object, TownCf814Obj *position,
                                                struct SpriteFrameState *sprite);
void move_flag_object_by_step_16_minus_8(TownObjectRecord *object, TownCf814Obj *obj, struct SpriteFrameState *sprite);
void move_flag_object_by_step_16_plus_8_plus_4(TownObjectRecord *object, TownCf814Obj *position,
                                               struct SpriteFrameState *sprite);
void move_flag_object_by_step_16_minus_4_minus_8(TownObjectRecord *object, TownCf814Obj *position,
                                                 struct SpriteFrameState *sprite);
void move_flag_object_by_step_32_plus_y_4(TownObjectRecord *state, TownCf814Obj *object,
                                          struct SpriteFrameState *sprite);

#endif
