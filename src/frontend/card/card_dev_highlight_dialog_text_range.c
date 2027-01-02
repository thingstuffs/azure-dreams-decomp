#include "common.h"
#include "frontend/card/server_menu.h"
#include "frontend/card/server_imports.h"
#include "engine/text.h"

/* Applies mode 1 to the whole row, then mode 0 to `count` entries starting at `first`. */
void card_dev_highlight_dialog_text_range(CardDevRowEntry *entries, s32 first, s32 count) {
    s32 i;

    card_server_set_style_for_tagged_glyph_entries(entries, CARD_TEXT_NORMAL);
    entries += first;
    for (i = 0; i < count; i++) {
        card_server_set_glyph_style_index(&entries[i], CARD_TEXT_SELECTED);
    }
}
