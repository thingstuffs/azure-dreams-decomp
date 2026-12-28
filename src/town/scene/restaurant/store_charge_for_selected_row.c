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
    s32 handler_result;
    u8 kind;

    slot = town_scene_root->event_data + town_scene_root->entry_index;
    kind = selected_dish_index;
    meal.kind = ITEM_KIND_MEAL;
    meal.subtype = kind;
    slot->progress.event_index = kind;
    handler_result = town_scene_root->services->get_item_buy_money(&meal);
    scene_charge = handler_result;
    slot->progress.value = handler_result;
    return handler_result;
}

/* The handler receives the low byte of the selected row.
 * slot is computed before kind is read, to match the original. */
