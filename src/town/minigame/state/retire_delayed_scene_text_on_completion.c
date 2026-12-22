#include "town/minigame/state.h"
#include "common.h"
#include "shared/object_flags.h"
#include "shared/object_node.h"
#include "town/scene/collection.h"

/* Clear the display flag after the delay and remove the text when the linked sequence finishes. */
void retire_delayed_scene_text_on_completion(TownCollectionText *text) {
    s16 state;
    TownCollectionSequence *status_data;
    u16 flags;

    state = text->state;
    status_data = text->sequence;
    switch (state) {
    case 0:
        text->timer--;
        if ((s16)text->timer > 0) {
            return;
        }
        flags = text->flags;
        flags &= 0xFFFD;
        text->flags = flags; text->state++;
        break;
    case 1:
        if (status_data->flags & TOWN_COLLECTION_FINISHED) {
            NODE_MARK_REMOVE(text);
        }
        break;
    }
}
