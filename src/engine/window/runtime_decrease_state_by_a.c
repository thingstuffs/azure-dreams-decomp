#include "records/Rec_D_80081FDC.h"
#include "common.h"

#include "engine/window.h"

/* Decreases the state field at offset 0x08 by 0xA0, clamping below zero and advancing the handler. */
void scroll_window_x_down_to_zero(WindowObjectBody *object) {
    Rec_D_80081FDC *state;
    Rec_D_80081FDC *updated_state;

    state = object->render.model;
    state->rotation_x = state->rotation_x - 0xA0;
    updated_state = object->render.model;
    if (updated_state->rotation_x < 0) {
        updated_state->rotation_x = 0;
        object->handler = &await_window_signal;
    }
}
