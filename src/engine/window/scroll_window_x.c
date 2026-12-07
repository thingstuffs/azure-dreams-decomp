#include "records/Rec_D_80081FDC.h"
#include "common.h"

#include "engine/window.h"
#include "engine/message/data.h"
#include "slus/data.h"





/* Decrease the stored value, clamp negatives to zero, and advance state below 0x100. */
void scroll_window_x(WindowObjectBody *state) {
    Rec_D_80081FDC *value_data;
    Rec_D_80081FDC *clamp_data;

    value_data = state->render.model;
    value_data->rotation_x = value_data->rotation_x - 0xA0;
    clamp_data = state->render.model;
    if (clamp_data->rotation_x < 0) {
        clamp_data->rotation_x = 0;
    }
    if (state->render.model->rotation_x < 0x100) {
        create_window_overlay_object(&scrolling_window_node_storage, &scrolling_window_display_storage, &message_window_object_template, (s32 *)state, 1, (u8 *)state->controller);
        state->state2 = 0;
        state->handler = &scroll_window_x_down_to_zero;
    }
}
