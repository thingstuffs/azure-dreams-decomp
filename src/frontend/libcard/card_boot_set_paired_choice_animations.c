#include "common.h"
#include "shared/timed_stream.h"

#include "frontend/libcard/paired_choice.h"
#include "frontend/libcard/interfaces.h"
#include "frontend/libcard.h"
#include "slus.h"

/* Start or clear cursors for changed choices according to their enable flags. Refresh the labels if either choice
 * changed. */
void card_boot_set_paired_choice_animations(CardChoiceOwner *choice, s32 *enable_flags, s32 *changed)
{
    void **commands_out;
    s32 slot_index;
    s32 updated;

    updated = 0;
    for (slot_index = 0; slot_index < 2; slot_index++) {
        if (changed[slot_index] != 0) {
            commands_out = &choice->pointers[2 + slot_index]->draw_commands;
            updated = 1;
            if (enable_flags[slot_index] != 0) {
                initialize_scaled_entry_cursor(&choice->choice_cursors[slot_index], &card_choice_cursor_data, commands_out);
            } else {
                *commands_out = 0;
                choice->choice_cursors[slot_index].output = 0;
            }
        }
    }
    if (updated != 0) {
        card_boot_refresh_paired_choice_labels(choice);
    }
}
