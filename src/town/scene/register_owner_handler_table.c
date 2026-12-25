#include "frontend/card/slot_details.h"
#include "common.h"
#include "town/scene.h"
#include "frontend/card/server_imports.h"

/* Links the 21 parts of the information panel in their drawing order. */
MenuDisplayNode *register_owner_handler_table(CardDevMenuEntry **entries) {
    return build_reverse_indexed_chain_80047358(entries, card_info_panel_draw_order, sizeof(card_info_panel_draw_order));
}
