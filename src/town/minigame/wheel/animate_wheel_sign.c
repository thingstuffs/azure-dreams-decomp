#include "common.h"
#include "shared/entity.h"
#include "shared/object_flags.h"
#include "sdk/libgte.h"
#include "town/minigame.h"
#include "town/scene/animation.h"

/* A sign over the fields of the wheel: comes down, swings, and flies up when the bet is open. */
void animate_wheel_sign(BettingSign *sign, ObjectPosition *motion) {
    if (sign->game->state == WHEEL_BET) {
        sign->state = WHEEL_SIGN_GO;
    }
    switch (sign->state) {
    case WHEEL_SIGN_COME:
        if ((motion->z.v += WORLD_UNITS(16)) < (s32)0xFF900000) {
            return;
        }
        sign->bob_phase = 0;
        motion->velocity_z.v = WORLD_UNITS(-4);
        sign->state = WHEEL_SIGN_SWING;
        return;
    case WHEEL_SIGN_SWING:
        motion->z.v += motion->velocity_z.v;
        motion->velocity_z.v += WORLD_UNITS(1) / 4;
        if (motion->velocity_z.v != WORLD_UNITS(4)) {
            return;
        }
        sign->state = WHEEL_SIGN_SWING_BACK;
        return;
    case WHEEL_SIGN_SWING_BACK:
        motion->z.v += motion->velocity_z.v;
        motion->velocity_z.v -= WORLD_UNITS(1) / 2;
        if (motion->velocity_z.v != WORLD_UNITS(-4)) {
            return;
        }
        sign->state = WHEEL_SIGN_SWING;
        return;
    case WHEEL_SIGN_SINE: {
        u16 phase;
        phase = (sign->bob_phase + 1) & WHEEL_SIGN_PHASE_MASK;
        sign->bob_phase = phase;
        motion->z.v = (rsin(phase << 6) << 7) - 0x700000;
        return;
    }
    case WHEEL_SIGN_GO: {
        s32 position;
        position = motion->z.v;
        position += 0xFFF00000;
        motion->z.v = position;
        if (position > WORLD_UNITS(-512)) {
            return;
        }
        NODE_MARK_REMOVE(sign);
        return;
    }
    }
}
