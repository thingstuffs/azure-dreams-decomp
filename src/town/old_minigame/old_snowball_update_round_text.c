#include "common.h"
#include "shared/object_node.h"
#include "town/scene/collection.h"
#include "town/scene/object.h"
#include "town/data.h"
#include "town/devkit/old_minigame_imports.h"
#include "shared/object_node_flags.h"
#include "shared/object_flags.h"
#include "town/minigame/snowball.h"
/* Snowball round score text: keep the number formatted, show it after its delay and mark it for removal when the game
 * is finished. */
void old_snowball_update_round_text(TextGlyphBody *text)
{
    s16 selector;
    s16 countdown;
    TownCollectionSequence *sequence;

    sequence = text->owner;
    old_minigame_format_decimal_field_space_padded(*text->number, old_minigame_strlen(text->text), text->text);
    selector = text->state;
    switch (selector) {
    case 0:
        countdown = --text->timer;
        if (countdown > 0) {
            return;
        }
        text->flags &= ~TEXT_HIDDEN; text->state++;
        return;
    case 1:
        if (sequence->flags & TOWN_COLLECTION_FINISHED) {
            u16 *flags = &NODE_HEADER(text)->flags;
            *flags |= NODE_REMOVE;
            scene_object_flags |= OBJECT_REMOVE_PENDING;
        }
    }
}
