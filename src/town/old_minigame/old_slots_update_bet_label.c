#include "common.h"
#include "shared/object_links.h"
#include "town/scene/animation.h"
#include "town/scene.h"
#include "town/data.h"
#include "town/devkit/old_minigame_imports.h"
#include "shared/object_node_flags.h"
#include "shared/object_flags.h"

/* Passes the linked value times 1000 to old_minigame_format_decimal_field_space_padded, then moves the label off the screen. */
void old_slots_update_bet_label(SlotValueLabel *label) {
    u16 *flags;
    s16 state;
    u16 shifted_y;
    SlotMachineBody *machine;

    state = label->state;
    machine = label->machine;
    switch (state) {
    case SLOT_LABEL_SHOW:
        old_minigame_format_decimal_field_space_padded(*label->units * OLD_SLOTS_UNIT, SLOT_LABEL_VALUE_WIDTH,
                                                       label->text + SLOT_LABEL_VALUE_OFFSET);
        if (machine->state != SLOTS_CLOSE) {
            break;
        }
        if (label->y >= 0x78) {
            label->step_y = 8;
        } else {
            label->step_y = -8;
        }
        label->state++;
        break;
    case SLOT_LABEL_EXIT:
        label->y += label->step_y;
        label->y += label->step_y >> 2;
        shifted_y = (label->y + 8) & 0xFFFF;
        if (shifted_y >= 0xF9U) {
            flags = &NODE_HEADER(label)->flags;
            *flags |= NODE_REMOVE;
            scene_object_flags |= OBJECT_REMOVE_PENDING;
        }
    }
}

