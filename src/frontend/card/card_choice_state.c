#include "frontend/libcard/paired_choice.h"
#include "frontend/libcard/interfaces.h"
#include "common.h"
#include "frontend/libcard.h"
#include "frontend/card.h"
/* Update the paired card choice selection and animation state. */



/* Stores a value in the object's embedded state and processes that state. */
void card_boot_set_paired_choice_selection(ObjectNodeHeader *object_addr, s32 selection) {
    CardChoiceOwner *choice = NODE_BODY(object_addr);
    choice->selection = selection;
    card_boot_refresh_paired_choice_labels(choice);
}

/* Pass the node's body to card_boot_set_paired_choice_animations, which starts or stops the animation of each choice
 * marked active. */
void card_boot_update_paired_choice_animations(ObjectNodeHeader *base_addr, s32 *enable_flags, s32 *active_flags) {
    card_boot_set_paired_choice_animations(NODE_BODY(base_addr), enable_flags, active_flags);
}
