#include "common.h"
#include "shared/object_node.h"
#include "town/scene/collection.h"
#include "town/scene/object.h"
#include "town/data.h"
#include "town/devkit/old_minigame_imports.h"
/* Submit the linked value and retire the text node when the sequence finishes. */
void tick_timed_object_and_mark_complete(TownCollectionText *text)
{
    s16 selector;
    u16 value;
    TownCollectionSequence *sequence;

    sequence = text->sequence;
    func_80058588(*text->value, func_80071424(text->text), text->text);
    selector = text->state;
    switch (selector) {
    case 0:
        value = --text->timer;
        if ((value << 0x10) > 0) {
            return;
        }
        text->flags &= 0xFFFD; text->state++;
        return;
    case 1:
        if (sequence->flags & TOWN_COLLECTION_FINISHED) {
            u16 *flags = &NODE_HEADER(text)->flags;
            *flags |= 0x8000;
            scene_object_flags |= 0x8000;
        }
    }
}
