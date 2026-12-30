#include "common.h"
#include "shared/object_flags.h"
#include "shared/object_links.h"
#include "sdk/libc.h"
#include "engine/text.h"
#include "town/minigame.h"
#include "town/minigame/snowball.h"

/* Snowball total score text: shows after its delay the sum of the eight round scores, and is marked for removal when
 * the game is finished. */
void tick_summed_scene_value_text(TextGlyphBody *text) {
    s32 value_index;
    s32 total;
    TownCollectionSequence *linked_object;

    total = 0;
    value_index = SNOWBALL_LAST_ROUND;
    linked_object = text->owner;
    do {
        total += snowball_round_scores[value_index];
        value_index -= 1;
    } while (value_index >= 0);
    switch (text->state) {
    case 0:
        text->timer--;
        if (text->timer > 0) {
            return;
        }
        text->flags &= ~TEXT_HIDDEN;
        text->state++;
        break;
    case 1:
        format_decimal_field_space_padded(total, strlen(text->text),
                                          text->text);
        if (linked_object->flags & TOWN_COLLECTION_FINISHED) {
            *(&NODE_HEADER(text)->flags) |= NODE_REMOVE;
            object_flag_block.flags |= OBJECT_REMOVE_PENDING;
        }
        break;
    }
}
