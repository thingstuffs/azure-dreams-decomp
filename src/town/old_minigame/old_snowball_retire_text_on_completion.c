#include "common.h"
#include "town/scene/collection.h"
#include "shared/object_flags.h"
#include "shared/object_node.h"
#include "town/scene/dialogue.h"
#include "town/data.h"
#include "town/minigame/snowball.h"

/* Clears text flag 2 after a delay, then marks the text node for removal when the linked flag is set. */
void old_snowball_retire_text_on_completion(TextGlyphBody *text) {
    s16 state;
    s32 remaining;
    u16 next_state;
    u16 text_flags;
    TownCollectionSequence *sequence;

    state = text->state;
    sequence = text->owner;
    switch (state) {
    case 0:
        remaining = --text->timer;
        if (remaining <= 0) {
            next_state = text->state;
            text_flags = text->flags;
            next_state++;
            text_flags &= ~TEXT_HIDDEN;
            text->flags = text_flags;
            text->state = next_state;
            return;
        }
        return;
    case 1:
        if (sequence->flags & TOWN_COLLECTION_FINISHED) {
            u16 *node_flags = &NODE_HEADER(text)->flags;
            *node_flags |= NODE_REMOVE;
            scene_object_flags |= OBJECT_REMOVE_PENDING;
        }
        /* fall through */
    default:
        return;
    }
}
