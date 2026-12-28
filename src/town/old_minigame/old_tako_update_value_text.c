#include "common.h"
#include "town/scene/score_sprite_data.h"
#include "town/scene.h"
#include "town/data.h"
#include "town/devkit/old_minigame_imports.h"
#include "shared/object_node_flags.h"
#include "shared/object_flags.h"

/* Update of a tako game counter in state 0: writes the value into its text, and removes the text at game over. */
void old_tako_update_value_text(TextGlyphBody *text_display) {
    u16 *flags;
    TownScoreCounterBody *linked_record;

    linked_record = text_display->owner;
    if (text_display->state == 0) {
        format_decimal_field_space_padded_80058588(*text_display->number, strlen_80071424(text_display->text),
            text_display->text);
        if (linked_record->flags & TAKO_GAME_OVER) {
            flags = &NODE_HEADER(text_display)->flags;
            *flags |= NODE_REMOVE;
            scene_object_flags |= OBJECT_REMOVE_PENDING;
        }
    }
}
