#include "frontend/card/slot_details.h"
#include "common.h"
#include "town/scene.h"
#include "frontend/card/server_imports.h"

/* Links the 21 parts of the information panel in their drawing order. */
MenuDisplayNode *link_card_info_panel_entries(CardDevMenuEntry **entries) {
    return card_server_build_reverse_indexed_chain(entries, card_info_panel_draw_order,
                                                   sizeof(card_info_panel_draw_order));
}
