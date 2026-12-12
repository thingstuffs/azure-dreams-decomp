#include "common.h"
#include "shared/game_work.h"
#include "shared/vector.h"
#include "slus/data.h"
#include "engine/resource/camera_shake.h"

/* The horizontal shift reads the amplitude's integer half through
 * timed_entity_motion_delta_alias at offset 6. */
void apply_camera_shake(MATRIX *matrix)
{
    GameWork *direction_state = &g_game_work;
    CameraShakeState *motion_state = &timed_entity_motion_state;

    if (motion_state->ticks != 0) {
        if (direction_state->frame_counter & 2) {
            matrix->t[1] += motion_state->amplitude.w.i >> 1;
        } else {
            matrix->t[1] -= motion_state->amplitude.w.i >> 1;
        }

        if (direction_state->frame_counter & 1) {
            matrix->t[0] += (s16)timed_entity_motion_delta_alias[0] >> 2;
        } else {
            matrix->t[0] -= (s16)timed_entity_motion_delta_alias[0] >> 2;
        }

        timed_entity_motion_state.ticks -= 1;
        if (timed_entity_motion_state.ticks == 0 ||
            (timed_entity_motion_state.amplitude.v -= timed_entity_motion_state.step,
             timed_entity_motion_state.amplitude.v < 0)) {
            timed_entity_motion_state.amplitude.v = 0;
        }
    }
}
