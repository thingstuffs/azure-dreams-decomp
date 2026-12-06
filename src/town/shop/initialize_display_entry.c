#include "common.h"
#include "town/shop/display_element_layout_g00630.h"
#include "town/shop.h"
#include "town/shop/monster_status_display_chains_g00632.h"


/* Run four setup routines with the supplied context and data. */
void initialize_display_entry(ActorRecord *actor, ItemMenuPart **data, SpritePartCommand *value) {
    layout_three_display_elements(actor, data, value);
    build_display_entry_string(actor, data);
    format_and_display_entity_stats(actor, data);
    populate_display_rows(actor, data);
}
