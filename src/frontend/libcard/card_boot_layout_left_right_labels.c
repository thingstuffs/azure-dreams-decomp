#include "frontend/libcard/paired_choice.h"
#include "common.h"
#include "shared/widget_views.h"
#include "frontend/libcard.h"
#include "main/data.h"
#include "frontend/libcard/message.h"


/* Set the positions and data pointers for the left and right entries. */
void card_boot_layout_left_right_labels(CardChoiceOwner *choice) {
    CardChoiceDisplayNode *left_entry;

    left_entry = choice->pointers[0];
    left_entry->block->fields.x = 0x40;
    left_entry->block->fields.y = 0x20;
    left_entry->draw_commands = card_choice_left_label_payload;
    left_entry = (choice->pointers[1]);
    left_entry->block->fields.x = 0xC0;
    left_entry->block->fields.y = 0x20;
    left_entry->draw_commands = card_choice_right_label_payload;
}
