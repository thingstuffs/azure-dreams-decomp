#include "common.h"

#include "engine/entity.h"
#include "engine/town.h"

/* Runs the three runtime routines in sequence. */
void reset_town_items(void) {
    reset_story_mode_and_item_flags();
    return_slotted_familiars_to_town();
    delete_all_town_items();
}
