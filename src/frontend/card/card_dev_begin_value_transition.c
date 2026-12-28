#include "common.h"
#include "frontend/card.h"
#include "frontend/card/command_panel.h"
#include "shared/object_node.h"

/* Starts a transition of a card menu panel from its current target row to the given one; does nothing without a
 * panel. */
void card_dev_begin_option_row_transition(ObjectNodeHeader *object, s32 new_value) {
    s32 previous_value;

    if (object != NULL) {
        CardDevCommandPanel *panel = NODE_BODY(object);

        previous_value = panel->target_row;
        panel->frame = 0;
        panel->frames = 3;
        panel->target_row = new_value;
        panel->start_row = previous_value;
    }
}
