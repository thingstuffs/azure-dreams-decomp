#include "common.h"
#include "shared/object_flags.h"
#include "shared/object_node.h"
#include "sdk/libc.h"
#include "engine/text.h"
#include "town/minigame/state.h"
#include "town/minigame.h"

/* Submits text for a zero-state entry and sets flags when requested by its configuration. */
void update_value_text_entry(TextGlyphBody *text_entry) {
    TakoMinigameState *text_config;

    text_config = text_entry->owner;
    if (text_entry->state == 0) {
        format_decimal_field_space_padded(*text_entry->value, strlen(text_entry->text),
            text_entry->text);
        if (text_config->flags & TAKO_GAME_OVER) {
            NODE_MARK_REMOVE(text_entry);
        }
    }
}
