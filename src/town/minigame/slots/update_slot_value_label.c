#include "common.h"
#include "shared/object_flags.h"
#include "engine/text.h"
#include "town/minigame.h"
#include "shared/object_node.h"

enum { SLOT_LABEL_DIGITS = 5 };
enum { SLOTS_BET_UNIT = 100 };

/* Updates the display value and retires the label once it leaves the screen.
 * The second increment adds a quarter of the signed step. */
void update_slot_value_label(SlotValueLabel *label)
{
    SlotMachineBody *machine;
    s16 state;

    state = label->state;
    machine = label->machine;

    switch (state) {
    case SLOT_LABEL_SHOW:
        format_decimal_field_space_padded((*label->units) * SLOTS_BET_UNIT, SLOT_LABEL_DIGITS,
                                          label->text + SLOT_LABEL_VALUE_OFFSET);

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

    case SLOT_LABEL_EXIT:
        label->y += label->step_y;
        label->y += label->step_y >> 2;
        if (label->y < -8 || label->y > 240) {
            NODE_MARK_REMOVE(label);
        }
        break;
    }
}
