#include "common.h"
#include "shared/game_work.h"
#include "shared/pad_state.h"

/* The held buttons are read and written as g_game_work.buttons; the history view that
 * starts at the same member holds the previous reading (old) and the newly pressed
 * buttons (trg). */


#include "engine/scene.h"

/* Updates controller state, clears invalid readings, and records newly pressed buttons. */
void update_controller_buttons_and_triggers(void)
{
    GameWork *pad_state = &g_game_work;
    /* BYTES: the two later words are stored through a pointer to the held word; naming the members gives a smaller frame. */
    ControllerButtonHistory *history = (ControllerButtonHistory *)&pad_state->buttons;
    s32 prev_buttons = pad_state->buttons;
    s32 buttons;

    history->old = prev_buttons;
    pad_state->buttons = read_combined_controller_buttons(0);

    if ((pad_state->buttons & PAD_DIRECTIONS) == 0xF000) {
        pad_state->buttons = 0;
    }

    buttons = pad_state->buttons;
    history->trg = (buttons ^ history->old) & buttons;
}
