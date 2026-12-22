#include "common.h"
#include "shared/object_flags.h"
#include "sdk/libc.h"
#include "engine/text.h"
#include "town/minigame.h"
#include "shared/object_node.h"


/* Displays a timed message and signals completion when its owner is ready. */
void tick_scene_value_text(TownCollectionText *message)
{
    u16 timer;
    TownCollectionSequence *owner;

    owner = message->sequence;
    format_decimal_field_space_padded(
        *message->value,
        strlen(message->text),
        message->text);

    switch (message->state) {
    case 0:
        message->timer--;
        if ((s16)message->timer <= 0) {
            message->flags &= 0xFFFD;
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
