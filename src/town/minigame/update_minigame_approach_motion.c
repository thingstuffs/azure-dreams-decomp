#include "common.h"
#include "shared/entity.h"
#include "shared/object_flags.h"
#include "sdk/libgte.h"
#include "town/minigame.h"
#include "town/scene/animation.h"



/* Update motion through approach, oscillation, and withdrawal, flagging completion. */
void update_minigame_approach_motion(ApproachMotionObject *motion_state, ObjectPosition *motion) {
    if (motion_state->owner->state == WHEEL_BET) {
        motion_state->state = WHEEL_SIGN_GO;
    }
    switch (motion_state->state) {
    case WHEEL_SIGN_COME:
        if ((motion->z.v += WORLD_UNITS(16)) < (s32)0xFF900000) {
            return;
        }
        motion_state->phase = 0;
        motion->velocity_z.v = WORLD_UNITS(-4);
        motion_state->state = WHEEL_SIGN_SWING;
        return;
    case WHEEL_SIGN_SWING:
        motion->z.v += motion->velocity_z.v;
        motion->velocity_z.v += WORLD_UNITS(1) / 4;
        if (motion->velocity_z.v != WORLD_UNITS(4)) {
            return;
        }
        motion_state->state = WHEEL_SIGN_SWING_BACK;
        return;
    case WHEEL_SIGN_SWING_BACK:
        motion->z.v += motion->velocity_z.v;
        motion->velocity_z.v -= WORLD_UNITS(1) / 2;
        if (motion->velocity_z.v != WORLD_UNITS(-4)) {
            return;
        }
        motion_state->state = WHEEL_SIGN_SWING;
        return;
    case WHEEL_SIGN_SINE: {
        u16 phase;
        phase = (motion_state->phase + 1) & 0x7F;
        motion_state->phase = phase;
        motion->z.v = (rsin(phase << 6) << 7) - 0x700000;
        return;
    }
    case WHEEL_SIGN_GO: {
        s32 position;
        position = motion->z.v;
        position += 0xFFF00000;
        motion->z.v = position;
        if ((s32)0xFE000000 < position) {
            return;
        }
        NODE_MARK_REMOVE(motion_state);
        return;
    }
    }
}
