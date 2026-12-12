#include "common.h"
#include "shared/object_flags.h"
#include "shared/object_node.h"
#include "sdk/libc.h"
#include "engine/text.h"
#include "town/minigame/state.h"
#include "town/minigame.h"

/* Submits text for a zero-state entry and sets flags when requested by its configuration. */
void update_value_text_entry(TextEntryObject *text_entry) {
    TakoMinigameState *text_config;

    text_config = text_entry->configuration;
    if (text_entry->state == 0) {
        format_decimal_field_space_padded(*text_entry->value, strlen(text_entry->text),
            text_entry->text);
        if (text_config->flags & 8) {
            NODE_HEADER(text_entry)->flags |= NODE_REMOVE;
            object_flag_block.flags = (s32) (object_flag_block.flags | OBJECT_REMOVE_PENDING);
        }
    }
}
