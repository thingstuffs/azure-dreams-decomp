#include "common.h"
#include "shared/town_event_buffer.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"
#include "town/scene/value_handler_modes_g00712.h"
#include "town/scene.h"
#include "town/scene/hooks.h"
#include "town/data.h"

/* Complete a purchase: apply the marked furniture, add the other marked goods to the item list and take scene_price
 * from the town money. */
void process_goods_and_charge_price(void) {
    GameState *context;

    process_flagged_goods_entries();
    process_lshop_entries_default(town_event_records);
    context = town_scene_root->town_state;
    context->town_money -= scene_price;
}
