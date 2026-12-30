#include "common.h"
#include "shared/town_event_buffer.h"
#include "town/scene/general_store/purchase_and_sale_entries.h"
#include "town/scene.h"


/* Calls process_lshop_entries_after_header with town_event_records. */
void process_town_event_entries(void) {
    process_lshop_entries_after_header(town_event_records);
}
