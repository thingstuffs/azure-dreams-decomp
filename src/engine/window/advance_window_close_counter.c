#include "records/Rec_D_80081FDC.h"
#include "common.h"
#include "engine/window.h"

#include "slus/data.h"

/* Increase the counter by 64 and advance the callback after it exceeds 1024. */
void advance_window_close_counter(WindowObjectBody *state) {
    Rec_D_80081FDC *counter_state;

    counter_state = state->render.model;
    counter_state->rotation_x = counter_state->rotation_x + 0x40;
    if (state->render.model->rotation_x >= 0x401) {
        state->child_state[0] = 0xFF;
        state->child_state[1] = 0xFF;
        state->handler = &cleanup_window_object;
    }
}
