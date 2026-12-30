#include "common.h"

#include "engine/entity.h"
#include "engine/town.h"

/* Reset story mode and item flags, return familiars to their town slots and delete the remaining items. */
void reset_town_items(void) {
    reset_story_mode_and_item_flags();
    return_slotted_familiars_to_town();
    remove_all_town_items();
}
