#include "common.h"
#include "frontend/libcard/interfaces.h"
#include "frontend/libcard.h"

/* Move the command panel's selection to selected_entry, keeping the previous one, and start a transition of 3
 * frames. */
void card_boot_start_command_selection_transition(ObjectNodeHeader *panel, s32 selected_entry) {
    CardCommandPanelBody *panel_body;
    s32 start_row;

    if (panel != NULL) {
        panel_body = NODE_BODY(panel);
        start_row = panel_body->selected_entry;
        panel_body->transition_tick = 0;
        panel_body->transition_frames = 3;
        panel_body->selected_entry = selected_entry;
        panel_body->previous_selection = start_row;
    }
}
