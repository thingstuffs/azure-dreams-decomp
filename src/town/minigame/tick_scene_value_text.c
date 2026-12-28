#include "common.h"
#include "shared/object_flags.h"
#include "sdk/libc.h"
#include "engine/text.h"
#include "town/minigame.h"
#include "shared/object_node.h"


/* Snowball round score text: keeps the number formatted, shows it after its delay and marks it for removal when the
 * game is finished. */
void tick_scene_value_text(TextGlyphBody *message)
{
    TownCollectionSequence *owner;

    owner = message->owner;
    format_decimal_field_space_padded(
        *message->number,
        strlen(message->text),
        message->text);

    switch (message->state) {
    case 0:
        message->timer--;
        if (message->timer <= 0) {
            message->flags &= ~TEXT_HIDDEN;
            message->state++;
        }
        break;

    case 1:
        if (owner->flags & TOWN_COLLECTION_FINISHED) {
            NODE_MARK_REMOVE(message);
        }
        break;
    }
}
