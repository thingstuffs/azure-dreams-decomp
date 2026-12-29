#include "common.h"
#include "dungeon/item.h"
#include "sdk/libgte.h"
#include "shared/direction.h"


/* Computes a rounded direction between two points and updates flag bit 1. */
s32 get_rounded_facing_and_rounding_flag(s16 start_x, s16 start_y, s16 end_x, s16 end_y, u16 *flags) {
    u16 angle;
    u16 new_flags;
    s32 direction;

    direction = ratan2(end_y - start_y, end_x - start_x);
    angle = direction;
    if ((direction & 0x1FF) >= 0x100) {
        new_flags = *flags | ACTION_FACING_ROUNDED_UP;
    } else {
        new_flags = *flags & ~ACTION_FACING_ROUNDED_UP;
    }
    *flags = new_flags;
    return (u16)(angle + ANGLE_STEP / 2) & ANGLE_OCTANT_MASK;
}
