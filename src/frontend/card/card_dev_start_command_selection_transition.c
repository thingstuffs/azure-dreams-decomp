#include "common.h"
#include "frontend/card.h"
#include "frontend/card/command_panel.h"
#include "shared/object_node.h"

/* Starts a transition of a card menu panel from its current target row to the given one; does nothing without a
 * panel. */
void card_dev_start_command_selection_transition(ObjectNodeHeader *object, s32 target_row) {
    s32 start_row;

    if (object != NULL) {
        CardDevCommandPanel *panel = NODE_BODY(object);

        start_row = panel->target_row;
        panel->transition_tick = 0;
        panel->transition_frames = 3;
        panel->target_row = target_row;
        panel->start_row = start_row;
    }
}
