#include "common.h"
#include "shared/game_work.h"
#include "shared/pad_state.h"

#include "engine/scene.h"

/* Updates controller state, clears invalid readings, and records newly pressed buttons. */
void update_controller_buttons_and_triggers(void)
{
    GameWork *work = &g_game_work;
    ControllerButtonHistory *history = &work->controller;
    s32 buttons;

    history->previous = work->controller.held;
    work->controller.held = read_combined_controller_buttons(0);

    if ((history->held & PAD_DIRECTIONS) == PAD_DIRECTIONS) {
        work->controller.held = 0;
    }

    buttons = work->controller.held;
    history->pressed = (buttons ^ history->previous) & buttons;
}
