#include "common.h"
#include "shared/object_links.h"
#include "town/scene/animation.h"
#include "town/scene.h"
#include "town/data.h"
#include "town/devkit/old_minigame_imports.h"
#include "shared/object_node_flags.h"

/* Passes the linked value times 1000 to format_decimal_field_space_padded_80058588, then moves the label off the screen. */
void animate_linked_value_threshold(SlotValueLabel *label) {
    u16 *flags;
    s16 state;
    u16 threshold_value;
    SlotMachineBody *machine;

    state = label->state;
    machine = label->machine;
    switch (state) {
    case 0:
        format_decimal_field_space_padded_80058588(*label->units * 0x3E8, 5, label->text + 4);
        if (machine->state != 3) {
            break;
        }
        if (label->y >= 0x78) {
            label->step_y = 8;
        } else {
            label->step_y = -8;
        }
        label->state++;
        break;
    case 1:
        label->y += label->step_y;
        label->y += label->step_y >> 2;
        threshold_value = (label->y + 8) & 0xFFFF;
        if (threshold_value >= 0xF9U) {
            flags = &NODE_HEADER(label)->flags;
            *flags |= NODE_REMOVE;
            scene_object_flags |= 0x8000;
        }
    }
}

