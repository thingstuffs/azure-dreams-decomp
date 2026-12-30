#include "common.h"
#include "frontend/card.h"
#include "frontend/card/server_imports.h"

/* Links the 21 parts of the information panel in their drawing order. */
MenuDisplayNode *card_info_bind_template(struct CardDevMenuEntry **entries) {
    return card_server_build_reverse_indexed_chain(entries, card_info_panel_draw_order,
                                                   sizeof(card_info_panel_draw_order));
}
