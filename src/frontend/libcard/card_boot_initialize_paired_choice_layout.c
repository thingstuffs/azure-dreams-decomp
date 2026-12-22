#include "common.h"
#include "frontend/libcard/paired_choice.h"

#include "frontend/libcard/interfaces.h"
#include "main/data.h"
#include "frontend/libcard.h"

/* Update the record using the two shared data addresses. */
void card_boot_initialize_paired_choice_layout(CardChoiceOwner *choice) {
    card_boot_layout_left_right_labels(choice);
    position_paired_choice_items(choice);
    card_boot_set_paired_choice_animations(choice, card_paired_choice_initial_enables, card_paired_choice_initial_updates);
    card_boot_refresh_paired_choice_labels(choice);
}
