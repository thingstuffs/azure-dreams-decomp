#include "common.h"
#include "shared/object_node.h"
#include "shared/object_flags.h"
#include "m2c_compat.h"
#include "shared/object_links.h"
#include "sdk/libc.h"
#include "engine/text.h"
#include "town/minigame/object.h"

/* Process the entry text when its state is zero and propagate the linked flags. */
void refresh_mogura_counter_text(TownTextSpriteInit *entry) {
    MoleGameController *text_info;

    text_info = (MoleGameController *)entry->owner;
    if (entry->state == 0) {
        format_decimal_field_space_padded(*entry->value_source, strlen(entry->text),
            entry->text);
        if (text_info->flags & 2) {
            NODE_HEADER(entry)->flags |= NODE_REMOVE;
            object_flag_block.flags |= OBJECT_REMOVE_PENDING;
        }
    }
}
