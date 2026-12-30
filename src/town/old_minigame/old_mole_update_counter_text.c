#include "common.h"
#include "town/scene/flags.h"
#include "town/scene/animation.h"
#include "shared/object_node.h"
#include "town/data.h"
#include "town/devkit/old_minigame_imports.h"
#include "shared/object_node_flags.h"
#include "shared/object_flags.h"

/* While its state is 0, rewrites the counter's number into its text, and marks the label for removal once the mole
 * game is over. */
void old_mole_update_counter_text(TextGlyphBody *label) {
    MoleGameController *owner;

    owner = label->owner;
    if (label->state == 0) {
        old_minigame_format_decimal_field_space_padded(*label->number, old_minigame_strlen(label->text),
            label->text);
        if (owner->flags & MOLE_GAME_OVER) {
            u16 *flags = &NODE_HEADER(label)->flags;
            *flags |= NODE_REMOVE;
            scene_object_flags |= OBJECT_REMOVE_PENDING;
        }
    }
}
