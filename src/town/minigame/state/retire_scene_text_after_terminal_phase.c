#include "common.h"
#include "shared/object_flags.h"
#include "town/minigame/state.h"
#include "shared/object_node.h"
#include "town/scene/collection.h"



/* Shows the text when the snowball game reaches SNOWBALL_END, and marks it for removal once the game is finished. */
void retire_scene_text_after_terminal_phase(TextGlyphBody *text) {
    s16 state;
    TownCollectionSequence *entity;

    state = text->state;
    entity = text->owner;
    switch (state) {
    case 0:
        if (entity->state == SNOWBALL_END) {
            text->flags &= ~TEXT_HIDDEN;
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

