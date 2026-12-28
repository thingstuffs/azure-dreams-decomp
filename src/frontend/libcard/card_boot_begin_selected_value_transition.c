#include "common.h"
#include "frontend/libcard/interfaces.h"
#include "frontend/libcard.h"

/* Move the command panel's selection to selected_entry, keeping the previous one, and start a transition of 3
 * frames. */
void card_boot_begin_selected_value_transition(ObjectNodeHeader *panel, s32 selected_entry) {
    CardCommandPanelBody *state;
    s32 previous_value;

    if (panel != 0) {
        state = NODE_BODY(panel);
        previous_value = state->selected_entry;
        state->animation_tick = 0;
        state->animation_frames = 3;
        state->selected_entry = selected_entry;
        state->previous_selection = previous_value;
    }
}
