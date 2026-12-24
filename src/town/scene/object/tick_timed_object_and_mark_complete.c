#include "common.h"
#include "shared/object_node.h"
#include "town/scene/collection.h"
#include "town/scene/object.h"
#include "town/data.h"
#include "town/devkit/old_minigame_imports.h"
#include "shared/object_node_flags.h"
/* Submit the linked value and retire the text node when the sequence finishes. */
void tick_timed_object_and_mark_complete(TownCollectionText *text)
{
    s16 selector;
    s16 value;
    TownCollectionSequence *sequence;

    sequence = text->sequence;
    format_decimal_field_space_padded_80058588(*text->value, strlen_80071424(text->text), text->text);
    selector = text->state;
    switch (selector) {
    case 0:
        value = --text->timer;
        if (value > 0) {
            return;
        }
        text->flags &= 0xFFFD; text->state++;
        return;
    case 1:
        if (sequence->flags & TOWN_COLLECTION_FINISHED) {
            u16 *flags = &NODE_HEADER(text)->flags;
            *flags |= NODE_REMOVE;
            scene_object_flags |= 0x8000;
        }
    }
}
