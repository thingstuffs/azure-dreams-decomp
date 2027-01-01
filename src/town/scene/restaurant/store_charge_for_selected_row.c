#include "shared/item_ids.h"
#include "common.h"
#include "town/scene/state_data.h"
#include "shared/record_ptrs.h"
#include "town/scene.h"
#include "shared/town_root.h"
#include "town/data.h"
#include "shared/dungeon_item_entries.h"

/* Prices the selected dish, stores the charge and dish row in the current progress entry and returns the charge. */
s32 store_charge_for_selected_row(void) {
    DungeonItemEntry meal;
    TownProgressEntry *slot; /* this scene's charge entry: the charge in value, the row in event_index */
    s32 price;
    u8 dish_index;

    slot = town_scene_root->event_data + town_scene_root->entry_index;
    dish_index = selected_dish_index;
    meal.kind = ITEM_KIND_MEAL;
    meal.subtype = dish_index;
    slot->progress.event_index = dish_index;
    price = town_scene_root->services->get_item_buy_money(&meal);
    scene_charge = price;
    slot->progress.value = price;
    return price;
}

/* Compute the progress slot before reading the selected dish index.
 * Use the low byte of that index for both the meal subtype and the saved event index. */
