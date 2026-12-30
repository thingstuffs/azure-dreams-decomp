#include "common.h"
#include "shared/object_node.h"
#include "shared/object_flags.h"
#include "shared/object_links.h"
#include "sdk/libc.h"
#include "engine/text.h"
#include "town/minigame/object.h"

/* While its state is 0, rewrites the counter's number into its text, and marks the text for removal once the mole
 * game is over. */
void refresh_mogura_counter_text(TextGlyphBody *counter_text) {
    MoleGameController *controller;

    controller = counter_text->owner;
    if (counter_text->state == 0) {
        format_decimal_field_space_padded(*counter_text->number, strlen(counter_text->text),
                                          counter_text->text);
        if (controller->flags & MOLE_GAME_OVER) {
            NODE_MARK_REMOVE(counter_text);
        }
    }
}
