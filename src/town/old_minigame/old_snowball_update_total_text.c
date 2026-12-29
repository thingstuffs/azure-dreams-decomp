#include "common.h"
#include "shared/object_node.h"
#include "town/scene/collection.h"
#include "town/scene/object.h"
#include "town/data.h"
#include "town/devkit/old_minigame_imports.h"
#include "shared/object_node_flags.h"
#include "shared/object_flags.h"
#include "town/minigame/snowball.h"


/* Waits for a delay, passes the eight-entry sum to format_decimal_field_space_padded_80058588, and handles a linked cleanup flag. */
void old_snowball_update_total_text(TextGlyphBody *text) {
    s16 *round_count;
    s32 remaining;
    s32 total;
    s16 countdown;
    u16 next_state;
    u16 flags;
    TownCollectionSequence *sequence;

    total = 0;
    remaining = SNOWBALL_LAST_ROUND;
    round_count = collection_round_item_counts_tail;
    sequence = text->owner;
    do {
        total += *round_count;
        round_count -= 1;
        remaining -= 1;
    } while (remaining >= 0);
    switch (text->state) {
    case 0:
        countdown = --text->timer;
        if (countdown > 0) {
            return;
        }
        next_state = text->state;
        flags = text->flags;
        next_state += 1;
        flags &= ~TEXT_HIDDEN;
        text->flags = flags;
        text->state = next_state;
        return;
    case 1:
        format_decimal_field_space_padded_80058588(total, strlen_80071424(text->text), text->text);
        if (sequence->flags & TOWN_COLLECTION_FINISHED) {
            u16 *node_flags = &NODE_HEADER(text)->flags;
            *node_flags |= NODE_REMOVE;
            scene_object_flags |= OBJECT_REMOVE_PENDING;
        }
        return;
    default:
        return;
    }
}
