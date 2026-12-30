#include "frontend/card/choice_panel.h"
#include "common.h"
#include "frontend/card.h"
#include "main/data.h"
#include "frontend/card/server_imports.h"


/* Places the panel's two choice entries side by side and sets up a choice cursor on each. */
void card_dev_layout_choice_pair_cursors(CardDevSlotMenu *panel) {
    CardMenuDisplayNode *entry;
    FrameNode *cursor_frames;

    cursor_frames = &card_dev_choice_cursor_data;
    entry = &panel->entry_table[2]->display;
    entry->block->fields.x = 0x40;
    entry->block->fields.y = 0x20;
    card_server_initialize_scaled_entry_cursor(&panel->cursors[0], cursor_frames, &entry->draw_commands);

    entry = &panel->entry_table[3]->display;
    entry->block->fields.x = 0xC0;
    entry->block->fields.y = 0x20;
    card_server_initialize_scaled_entry_cursor(&panel->cursors[1], cursor_frames, &entry->draw_commands);
}
