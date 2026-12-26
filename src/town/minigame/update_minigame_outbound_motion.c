#include "common.h"
#include "shared/object_flags.h"
#include "engine/text.h"
#include "town/minigame.h"
#include "shared/object_node.h"

/* Updates the display value and retires the label once it leaves the screen.
 * The second increment adds a quarter of the signed step. */
void update_minigame_outbound_motion(SlotValueLabel *label)
{
    SlotMachineBody *machine;
    s16 state;

    state = label->state;
    machine = label->machine;

    switch (state) {
    case 0:
        format_decimal_field_space_padded((*label->units) * 100, 5, label->text + 4);

        if (machine->state != SLOTS_CLOSE) {
            return;
        }

        if (label->y < 120) {
            label->step_y = -8;
        } else {
            label->step_y = 8;
        }
        label->state++;
        break;

    case 1:
        label->y += label->step_y;
        label->y += label->step_y >> 2;
        if (label->y < -8 || label->y > 240) {
            NODE_MARK_REMOVE(label);
        }
        break;
    }
}
