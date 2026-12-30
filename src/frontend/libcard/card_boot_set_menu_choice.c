#include "common.h"
#include "frontend/card.h"
#include "frontend/libcard.h"

/* Keep the channel in the chooser and its paired-choice panel in sync. */
void card_boot_set_menu_choice(CardChooser *chooser, s32 selected_channel) {
    CardChooserBody *chooser_body;

    if (chooser != NULL) {
        chooser_body = &chooser->body;
        chooser_body->selected_channel = selected_channel;
        card_boot_set_paired_choice_selection(chooser_body->choices, selected_channel);
    }
}
