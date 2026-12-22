#include "common.h"
#include "frontend/card.h"
#include "frontend/libcard.h"

/* Keep the channel in the chooser and its paired-choice panel in sync. */
void card_boot_set_menu_choice(CardChooser *chooser, s32 state_value) {
    CardChooserBody *state;

    if (chooser != 0) {
        state = &chooser->body;
        state->selected_channel = state_value;
        card_boot_set_paired_choice_selection(state->choices, state_value);
    }
}
