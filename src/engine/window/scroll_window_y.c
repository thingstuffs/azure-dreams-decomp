#include "common.h"

#include "engine/window/choice_info.h"
#include "engine/window.h"

/* Decreases the state field at offset 0x0A by 0x140, clamping below zero and advancing the handler. */
void scroll_window_y(WindowOverlayBody *object) {
    Rec_D_80081FDC *state;
    Rec_D_80081FDC *updated_state;

    state = object->draw.render.model;
    state->unk_0A = (u16) (state->unk_0A - 0x140);
    updated_state = object->draw.render.model;
    if ((s16) updated_state->unk_0A < 0) {
        updated_state->unk_0A = 0U;
        object->handler = &select_menu_initializer_from_message_handler;
    }
}
