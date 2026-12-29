#include "frontend/libcard/paired_choice.h"
#include "common.h"
#include "shared/widget_views.h"
#include "frontend/libcard.h"
#include "main/data.h"
#include "frontend/libcard/message.h"


/* Places the left and the right label of a card choice and gives them their sprite parts. */
void card_boot_layout_left_right_labels(CardChoiceOwner *choice) {
    CardChoiceDisplayNode *label_display;

    label_display = choice->pointers[0];
    label_display->block->fields.x = 0x40;
    label_display->block->fields.y = 0x20;
    label_display->draw_commands = card_choice_left_label_payload;
    label_display = (choice->pointers[1]);
    label_display->block->fields.x = 0xC0;
    label_display->block->fields.y = 0x20;
    label_display->draw_commands = card_choice_right_label_payload;
}
