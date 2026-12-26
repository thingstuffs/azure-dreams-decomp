#include "common.h"
#include "shared/object_node.h"
#include "shared/object_flags.h"
#include "shared/object_links.h"
#include "sdk/libc.h"
#include "engine/text.h"
#include "town/minigame/object.h"

/* Process the entry text when its state is zero and propagate the linked flags. */
void refresh_mogura_counter_text(TextGlyphBody *counter_text) {
    MoleGameController *text_info;

    text_info = counter_text->owner;
    if (counter_text->state == 0) {
        format_decimal_field_space_padded(*counter_text->value, strlen(counter_text->text),
            counter_text->text);
        if (text_info->flags & MOLE_GAME_OVER) {
            NODE_MARK_REMOVE(counter_text);
        }
    }
}
