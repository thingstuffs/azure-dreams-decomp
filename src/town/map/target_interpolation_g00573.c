/* Target interpolation. */
#include "town/map/target_interpolation_g00573.h"
#include "town/map.h"

/* Reset state when the value source changes; otherwise copy its three values. */
void follow_camera_target(TownCameraState *state) {
    ObjectPosition *values;

    values = state->target;
    if (values != state->previous_target) {
        state->steps = 9;
        state->track_target = interpolate_camera_to_target;
        state->unk14 = 0;
        state->unk18 = 0;
        state->unk1C = 0;
        state->previous_target = values;
        interpolate_camera_to_target(state);
        return;
    }
    state->position.x = values->x.v;
    state->position.y = state->target->y.v;
    state->position.z = state->target->z.v;
}

/* Restart interpolation when the target changes, otherwise advance toward its position. */
void interpolate_camera_to_target(TownCameraState *state) {
    s32 steps_left;
    ObjectPosition *target;

    target = state->target;
    if (target != state->previous_target) {
        state->steps = 9;
        state->unk14 = 0;
        state->unk18 = 0;
        state->unk1C = 0;
        state->previous_target = target;
        follow_camera_target(state);
        return;
    }
    state->position.x += (target->x.v - state->position.x) / state->steps;
    state->position.y += (state->target->y.v - state->position.y) / state->steps;
    state->position.z += (state->target->z.v - state->position.z) / state->steps;
    steps_left = state->steps - 1;
    state->steps = steps_left;
    if (steps_left <= 0) {
        state->track_target = follow_camera_target;
    }
}
