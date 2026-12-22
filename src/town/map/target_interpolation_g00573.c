/* Target interpolation.
 * Original-file evidence: inferred (adjacency/recipe/locality), inferred-strong - CL:town/func_800A7198, CL:town/func_800A7434, CL:town/func_800A74B0, CL:town/func_800A7588.
 */
#include "town/map/target_interpolation_g00573.h"
#include "town/map.h"

/* Reset state when the value source changes; otherwise copy its three values. */
void follow_camera_target(TownCameraState *state) {
    IntVector3 *values;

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
    state->position.x = values->x;
    state->position.y = state->target->y;
    state->position.z = state->target->z;
}

/* Restart interpolation when the target changes, otherwise advance toward its position. */
void interpolate_camera_to_target(TownCameraState *state) {
    s32 steps_left;
    IntVector3 *target;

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
    state->position.x += (target->x - state->position.x) / state->steps;
    state->position.y += (state->target->y - state->position.y) / state->steps;
    state->position.z += (state->target->z - state->position.z) / state->steps;
    steps_left = state->steps - 1;
    state->steps = steps_left;
    if (steps_left <= 0) {
        state->track_target = follow_camera_target;
    }
}
