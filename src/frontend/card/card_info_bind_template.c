#include "common.h"
#include "frontend/card/server_imports.h"
#include "frontend/card/slot_details.h"

MenuDisplayNode *card_info_bind_template(CardDevMenuEntry **entries) {
    return card_server_build_reverse_indexed_chain(entries, card_info_panel_draw_order,
                                                   sizeof(card_info_panel_draw_order));
}
