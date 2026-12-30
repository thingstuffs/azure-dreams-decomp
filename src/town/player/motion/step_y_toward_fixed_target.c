#include "common.h"
#include "town/player/motion.h"
#include "shared/sprite_frame_state.h"
#include "town/player/action_initializers.h"


/* Moves the halfword at +6 toward 0x300 by four and calls the next handler when it reaches that value. */
s32 step_y_toward_fixed_target(TownPlayerRecord *player, ObjectPosition *position, SpriteFrameState *sprite)
{
    s16 current;
    u16 current_y;
    s32 target_y;
    s32 facing;

    current = position->y.w.i;
    current_y = position->y.w.i;
    if (current < 0x300) {
        current = current_y + 4;
        position->y.w.i = current;
        if (current >= 0x300) {
            target_y = 0x300;
            position->y.w.i = target_y;
            facing = init_record_target_approach(player, position, sprite);
            return facing;
        }
    } else {
        current = current_y - 4;
        position->y.w.i = current;
        if (current < 0x301) {
            target_y = 0x300;
            position->y.w.i = target_y;
            facing = init_record_target_approach(player, position, sprite);
            return facing;
        }
    }
    target_y = 0x300;
    return target_y;
}
