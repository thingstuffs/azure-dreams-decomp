#include "common.h"
#include "shared/town_event_buffer.h"
#include "town/scene/general_store/purchase_and_sale_entries.h"
#include "town/scene.h"

/* Calls sell_flagged_entries_b with town_event_records. */
void process_town_event_entries(void) {
    sell_flagged_entries_b(town_event_records);
}
