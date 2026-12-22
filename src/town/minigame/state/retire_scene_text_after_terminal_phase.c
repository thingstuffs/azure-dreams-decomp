#include "common.h"
#include "shared/object_flags.h"
#include "town/minigame/state.h"
#include "shared/object_node.h"
#include "town/scene/collection.h"



/* Advances the context state and sets completion flags in response to entity fields. */
void retire_scene_text_after_terminal_phase(TownCollectionText *context) {
    s16 state;
    TownCollectionSequence *entity;

    state = context->state;
    entity = context->sequence;
    switch (state) {
    case 0:
        if (entity->state == 0xFF) {
            context->flags &= 0xFFFD;
            context->state++;
        }
        break;
    case 1:
        if (entity->flags & TOWN_COLLECTION_FINISHED) {
            NODE_MARK_REMOVE(context);
        }
        break;
    }
}

