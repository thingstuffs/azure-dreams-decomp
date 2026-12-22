#include "common.h"
#include "shared/object_flags.h"
#include "town/minigame/state.h"
#include "shared/object_node.h"
#include "town/scene/collection.h"



/* Advances the context state and sets completion flags in response to entity fields. */
void retire_scene_text_after_terminal_phase(TownCollectionText *text) {
    s16 state;
    TownCollectionSequence *entity;

    state = text->state;
    entity = text->sequence;
    switch (state) {
    case 0:
        if (entity->state == 0xFF) {
            text->flags &= 0xFFFD;
            text->state++;
        }
        break;
    case 1:
        if (entity->flags & TOWN_COLLECTION_FINISHED) {
            NODE_MARK_REMOVE(text);
        }
        break;
    }
}

