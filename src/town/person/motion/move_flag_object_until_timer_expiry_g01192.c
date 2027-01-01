/* Each move sets the X and Y steps once. The object moves while the decremented timer is positive and advances to the next phase on expiry. */
#include "town/person/motion/timed_flag_object_steps.h"

/* Moves the object by fixed steps until its timer expires, then advances the state. */
void move_flag_object_until_timer_expiry(TownObjectRecord *object, TownCf814Obj *target,
                                         struct SpriteFrameState *unused_sprite, s32 duration, s32 step_x, s32 step_y) {
    s32 initial_dx = step_x;
    s16 sequence_step = object->sequence_step;
    s32 initial_dy = step_y;

    switch (sequence_step) {
    case 0:
        object->timer = duration;
        target->step_x = initial_dx;
        target->step_y = initial_dy;
        object->sequence_step++;
        break;
    case 1:
        break;
    default:
        return;
    }

    initial_dx = initial_dy = 0;
    object->timer--;
    if (object->timer > 0) {
        target->x += target->step_x;
        target->y += target->step_y;
    } else {
        object->sequence_step = 0;
        object->phase++;
    }
}

/* Calls move_flag_object_until_timer_expiry with state, position, sprite, 32, 0, - 4. */
void move_flag_object_toward_negative_y(TownObjectRecord *object, TownCf814Obj *position,
                                        struct SpriteFrameState *sprite) {
    move_flag_object_until_timer_expiry(object, position, sprite, 32, 0, -4);
}

/* Count down from 16, stepping by (-4, 8) on the 15 ticks before expiry. */
void move_flag_object_by_step_16_minus_4_plus_8(TownObjectRecord *object, TownCf814Obj *position,
                                                struct SpriteFrameState *sprite) {
    move_flag_object_until_timer_expiry(object, position, sprite, 16, -4, 8);
}

/* Count down from 16, stepping by (8, -4) on the 15 ticks before expiry. */
void move_flag_object_by_step_16_plus_8_minus_4(TownObjectRecord *object, TownCf814Obj *position,
                                                struct SpriteFrameState *sprite) {
    move_flag_object_until_timer_expiry(object, position, sprite, 16, 8, -4);
}

/* Advance the object's timed movement with duration 16 and step (-8, 0). */
void move_flag_object_by_step_16_minus_8(TownObjectRecord *object, TownCf814Obj *obj, struct SpriteFrameState *sprite) {
    move_flag_object_until_timer_expiry(object, obj, sprite, 16, -8, 0);
}

/* Count down from 16, stepping by (8, 4) on the 15 ticks before expiry. */
void move_flag_object_by_step_16_plus_8_plus_4(TownObjectRecord *object, TownCf814Obj *position,
                                               struct SpriteFrameState *sprite) {
    move_flag_object_until_timer_expiry(object, position, sprite, 16, 8, 4);
}

/* Count down from 16, stepping by (-4, -8) on the 15 ticks before expiry. */
void move_flag_object_by_step_16_minus_4_minus_8(TownObjectRecord *object, TownCf814Obj *position,
                                                 struct SpriteFrameState *sprite) {
    move_flag_object_until_timer_expiry(object, position, sprite, 16, -4, -8);
}

/* Update object movement with a 32-tick duration and a positive Y step of 4. */
void move_flag_object_by_step_32_plus_y_4(TownObjectRecord *state, TownCf814Obj *object,
                                          struct SpriteFrameState *sprite) {
    move_flag_object_until_timer_expiry(state, object, sprite, 32, 0, 4);
}
