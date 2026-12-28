#include "common.h"

#include "engine/entity.h"
#include "engine/item.h"
#include "engine/scene.h"
#include "engine/town.h"

/* Runs the three Konami runtime routines in sequence. */
void delete_items_and_reset_state(void) {
    reset_story_mode_and_item_flags();
    delete_all_town_items();
    clear_town_monster_taken_from_hut_flags();
}
