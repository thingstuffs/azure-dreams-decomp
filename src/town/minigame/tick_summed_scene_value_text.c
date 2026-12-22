#include "common.h"
#include "shared/object_flags.h"
#include "shared/object_links.h"
#include "sdk/libc.h"
#include "engine/text.h"
#include "town/minigame.h"

/* Advances a text entry's delay, processes its string, and propagates the linked object's flag. */
void tick_summed_scene_value_text(TownCollectionText *text) {
    s32 value_index;
    s32 value_sum;
    TownCollectionSequence *linked_object;

    value_sum = 0;
    value_index = 7;
    linked_object = text->sequence;
    do {
        value_sum += snowball_round_scores[value_index];
        value_index -= 1;
    } while (value_index >= 0);
    switch (text->state) {
    case 0:
        text->timer--;
        if ((s16)text->timer > 0) {
            return;
        }
        text->flags &= 0xFFFD;
        text->state++;
        break;
    case 1:
        format_decimal_field_space_padded(value_sum, strlen(text->text),
                      text->text);
        if (linked_object->flags & TOWN_COLLECTION_FINISHED) {
            *(&NODE_HEADER(text)->flags) |= NODE_REMOVE;
            object_flag_block.flags |= OBJECT_REMOVE_PENDING;
        }
        break;
    }
}
