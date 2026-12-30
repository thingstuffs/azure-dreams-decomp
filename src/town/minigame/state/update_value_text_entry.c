#include "common.h"
#include "shared/object_flags.h"
#include "shared/object_node.h"
#include "sdk/libc.h"
#include "engine/text.h"
#include "town/minigame/state.h"
#include "town/minigame.h"

/* While its state is 0, rewrites the value into its text, and marks the text for removal once the tako game is over. */
void update_value_text_entry(TextGlyphBody *text_entry) {
    TakoMinigameState *controller;

    controller = text_entry->owner;
    if (text_entry->state == 0) {
        format_decimal_field_space_padded(*text_entry->number, strlen(text_entry->text),
                                          text_entry->text);
        if (controller->flags & TAKO_GAME_OVER) {
            NODE_MARK_REMOVE(text_entry);
        }
    }
}
