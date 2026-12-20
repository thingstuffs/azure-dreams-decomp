#include "common.h"
#include "shared/object_flags.h"
#include "engine/text.h"
#include "town/minigame.h"
#include "shared/object_node.h"

/* The label has a four-byte prefix and a five-column value. It
 * remains in place until process_slot_machine_state enters mode 3, the
 * countdown before closing the display. The sign of the vertical step
 * sends the label towards the nearer edge of the screen. */
typedef struct SlotValueLabel {
    u16 state;
    s16 step_y;
    char *text;
    u16 *units;
    SlotMachineState *machine;
    u8 pad_10[6];
    s16 y;
} SlotValueLabel;

/* Updates the display value and retires the label once it leaves the screen.
 * The second increment adds a quarter of the signed step. */
void update_minigame_outbound_motion(void *object)
{
    SlotValueLabel *label;
    SlotMachineState *machine;
    s16 state;
    register u16 units;

    label = object;
    state = ((s16)label->state);
    machine = label->machine;

    switch (state) {
    case 0:
        units = *label->units;
        format_decimal_field_space_padded(units * 100, 5, label->text + 4);

        if (machine->mode != 3) {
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
        if ((u16)(label->y + 8) >= 249) {
            NODE_HEADER(label)->flags |= NODE_REMOVE;
            object_flag_block.flags |= OBJECT_REMOVE_PENDING;
        }
        break;
    }
}
