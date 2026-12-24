#include "common.h"
#include "town/scene/score_sprite_data.h"
#include "town/scene.h"
#include "town/data.h"
#include "town/devkit/old_minigame_imports.h"
#include "shared/object_node_flags.h"

/* Processes a state-zero record and sets record/global flags if its linked record has bit 3 set. */
void update_number_display_record(RisingScoreTextDisplay *text_display) {
    u16 *flags;
    TownScoreCounterBody *linked_record;

    linked_record = text_display->controller;
    if (text_display->state == 0) {
        format_decimal_field_space_padded_80058588(*text_display->value, strlen_80071424(text_display->text),
            text_display->text);
        if (linked_record->flags & 8) {
            flags = &NODE_HEADER(text_display)->flags;
            *flags |= NODE_REMOVE;
            scene_object_flags |= 0x8000;
        }
    }
}
