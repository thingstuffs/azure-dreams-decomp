#include "common.h"
#include "shared/game_work.h"
#include "shared/vector.h"
#include "slus/data.h"
#include "engine/resource/camera_shake.h"
#include "slus.h"

/* The horizontal shift reads the amplitude's integer half through
 * timed_entity_motion_delta_alias at offset 6. */
void apply_camera_shake(MATRIX *matrix) {
    GameWork *game_work = &g_game_work;
    CameraShakeState *motion_state = &camera_shake_state;

    if (motion_state->ticks != 0) {
        if (game_work->frame_counter & 2) {
            matrix->t[1] += motion_state->amplitude.w.i >> 1;
        } else {
            matrix->t[1] -= motion_state->amplitude.w.i >> 1;
        }

        if (game_work->frame_counter & 1) {
            matrix->t[0] += (s16)timed_entity_motion_delta_alias[0] >> 2;
        } else {
            matrix->t[0] -= (s16)timed_entity_motion_delta_alias[0] >> 2;
        }

        camera_shake_state.ticks -= 1;
        if (camera_shake_state.ticks == 0 ||
            (camera_shake_state.amplitude.v -= camera_shake_state.amplitude_decrement,
             camera_shake_state.amplitude.v < 0)) {
            camera_shake_state.amplitude.v = 0;
        }
    }
}

/*
 * Stores the countdown and total amount, then computes the per-tick quotient in
 * camera_shake_state.
 */
void start_camera_shake(unsigned short countdown, unsigned int amplitude) {
    camera_shake_state.ticks = countdown;
    camera_shake_state.amplitude.w.i = amplitude;
    camera_shake_state.amplitude_decrement = amplitude / countdown;
}
