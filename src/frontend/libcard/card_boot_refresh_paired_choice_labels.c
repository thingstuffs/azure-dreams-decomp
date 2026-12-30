#include "common.h"
#include "frontend/libcard/interfaces.h"
#include "frontend/libcard.h"
#include "frontend/libcard/paired_choice.h"
#include "main/data.h"
#include "slus.h"

/* Restart enabled cursors and apply the current selection's tints to both label and cursor pairs. */
void card_boot_refresh_paired_choice_labels(CardChoiceOwner *choice) {
    s32 slot;
    const u8(*id_table)[2];
    s32 *tints;

    slot = 0;
    id_table = (const u8(*)[2])card_paired_choice_slot_order;
    tints = card_paired_choice_display_words;
    do {
        const u8(*row)[2];
        const u8(*second_row)[2];
        CardChoiceDisplayNode *first_link;
        CardChoiceDisplayNode *second_link;
        u8 id;
        u8 second_id;
        s32 *first_dest;
        s32 *second_dest;
        CardChoiceDisplayNode *entry;
        s32 first_tint;
        s32 second_tint;

        /* Subtracting the negative index keeps the shifted row index as
         * the first add operand. Direct indexing swaps the registers. */
        row = id_table - (-choice->selection);
        id = (*row)[slot];
        entry = choice->pointers[id + 2];
        if (entry->draw_commands != NULL) {
            init_scaled_entry_cursor(&choice->choice_cursors[id], card_paired_choice_cursor_templates[slot],
                                     &entry->draw_commands);
        }

        first_link = choice->pointers[slot];
        row = id_table - (-choice->selection);
        id = (*row)[slot];
        first_dest = &first_link->block->words[0];
        first_tint = tints[id];
        *first_dest = first_tint;

        second_link = choice->pointers[slot + 2];
        second_row = id_table - (-choice->selection);
        second_id = (*second_row)[slot];
        second_dest = &second_link->block->words[0];
        second_tint = tints[second_id];
        slot++;
        *second_dest = second_tint;
    } while (slot < 2);
}
