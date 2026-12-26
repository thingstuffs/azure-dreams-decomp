#include "shared/item_ids.h"
#include "common.h"
#include "town/scene/state_data.h"
#include "shared/record_ptrs.h"
#include "town/scene.h"
#include "shared/town_root.h"
#include "town/data.h"


/* Call the handler with the current kind and store its result in the current slot and global. */
s32 store_charge_for_selected_row(s32 unused_0, s32 unused_1, s32 unused_2, s32 unused_3) {
    u8 request[2];
    TownProgressEntry *slot; /* this scene's charge entry: the charge in value, the row in event_index */
    s32 handler_result;
    u8 kind;

    slot = town_scene_root->event_data + town_scene_root->entry_index;
    kind = selected_dish_index;
    request[1] = ITEM_KIND_MEAL;
    request[0] = kind;
    slot->progress.event_index = kind;
    handler_result = town_scene_root->services->get_item_buy_money(request);
    scene_charge = handler_result;
    slot->progress.value = handler_result;
    return handler_result;
}

/* The handler receives the low byte of the selected row.
 * slot is computed before kind is read, to match the original. */
